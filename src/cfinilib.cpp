#include "cfinilib.hpp"
#include "cattelib.h"

using namespace catalyst;

static BOOL is_horizontal_space(BYTE value) {
    return value == (BYTE) 0x09 || value == (BYTE) 0x20;
}

static void trim_span(const BYTE* input, NUINT* begin, NUINT* end) {
    while (*begin < *end && is_horizontal_space(input[*begin])) ++*begin;
    while (*end > *begin && is_horizontal_space(input[*end - (NUINT) 1])) --*end;
}

static BOOL decode_bounded(const BYTE* input, NUINT available, NUINT* consumed) {
    // Copy at most one UTF-8 sequence, with padding for the decoder's lookahead.
    CATALYST_UTF8_CODE_UNIT encoded[5] = { 0, 0, 0, 0, 0 };
    NUINT width = available < (NUINT) 4 ? available : (NUINT) 4;
    for (NUINT index = 0; index < width; ++index) encoded[index] = input[index];
    CODEPOINT codepoint;
    RESULT result = catte_utf8_decode(encoded, &codepoint, consumed);
    return status_code_is_success(result.status) && *consumed <= width;
}

CATALYST_RESULT cfini_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFINILIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset) {
    *count = 0;
    NUINT next = 0;
    NUINT written = 0;

    if (length >= (NUINT) 3 && input[0] == (BYTE) 0xEF && input[1] == (BYTE) 0xBB && input[2] == (BYTE) 0xBF) next = 3;
    while (next < length) {
        NUINT begin = next;
        while (next < length) {
            BYTE value = input[next];
            if (value == (BYTE) 0x0D || value == (BYTE) 0x0A) break;
            if (value < (BYTE) 0x80) {
                if ((value < (BYTE) 0x20 && value != (BYTE) 0x09) || value == (BYTE) 0x7F) {
                    *error_offset = next;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x02, 0);
                }
                ++next;
            } else {
                NUINT consumed;
                if (!decode_bounded(input + next, (NUINT) (length - next), &consumed)) {
                    *error_offset = next;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x03, 0);
                }
                next += consumed;
            }
        }
        NUINT end = next;
        if (next < length) {
            BYTE separator = input[next++];
            if (separator == (BYTE) 0x0D && next < length && input[next] == (BYTE) 0x0A) ++next;
        }
        trim_span(input, &begin, &end);
        if (begin == end || input[begin] == (BYTE) 0x3B) continue;

        CFINILIB_RECORD record;
        record.value_offset = 0;
        record.value_length = 0;
        NUINT nameBegin = begin;
        NUINT nameEnd = end;
        if (input[begin] == (BYTE) 0x5B) {
            ++nameBegin;
            NUINT closing = nameBegin;
            while (closing < end && input[closing] != (BYTE) 0x5D) ++closing;
            if (closing != end - (NUINT) 1) {
                *error_offset = begin;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x04, 0);
            }
            nameEnd = closing;
            trim_span(input, &nameBegin, &nameEnd);
            if (nameBegin == nameEnd) {
                *error_offset = begin;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x05, 0);
            }
            record.kind = CFINILIB_RECORD_KIND_SECTION;
        } else {
            NUINT equals = begin;
            while (equals < end && input[equals] != (BYTE) 0x3D) ++equals;
            if (equals == end) {
                *error_offset = begin;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x06, 0);
            }
            nameEnd = equals;
            trim_span(input, &nameBegin, &nameEnd);
            if (nameBegin == nameEnd) {
                *error_offset = begin;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x07, 0);
            }
            NUINT valueBegin = (NUINT) (equals + (NUINT) 1);
            trim_span(input, &valueBegin, &end);
            record.value_offset = valueBegin;
            record.value_length = (NUINT) (end - valueBegin);
            record.kind = CFINILIB_RECORD_KIND_ENTRY;
        }
        if (written == capacity) {
            *error_offset = begin;
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x08, 0);
        }
        record.name_offset = nameBegin;
        record.name_length = (NUINT) (nameEnd - nameBegin);
        records[written++] = record;
    }
    *count = written;
    *error_offset = length;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x01, 0);
}

static BYTE fold_section_ascii(BYTE value) {
    return value >= (BYTE) 0x41 && value <= (BYTE) 0x5A ? (BYTE) (value + (BYTE) 0x20) : value;
}

static BOOL span_equal(CFINILIB_SPAN left, CFINILIB_SPAN right, BOOL fold) {
    if (left.length != right.length) return FALSE;
    for (NUINT index = 0; index < left.length; ++index) {
        BYTE leftByte = left.data[index];
        BYTE rightByte = right.data[index];
        if (fold) {
            leftByte = fold_section_ascii(leftByte);
            rightByte = fold_section_ascii(rightByte);
        }
        if (leftByte != rightByte) return FALSE;
    }
    return TRUE;
}

static CFINILIB_SPAN span_from_record(const BYTE* input, NUINT offset, NUINT length) {
    CFINILIB_SPAN span = { input + offset, length };
    return span;
}

static void clear_section(CFINILIB_SECTION* section) {
    section->name.data = 0;
    section->name.length = 0;
}

static void clear_document(CFINILIB_DOCUMENT* document) {
    for (NUINT index = 0; index < document->section_capacity; ++index) clear_section(&document->sections[index]);
    document->entry_count = 0;
}

static NUINT entry_index(const CFINILIB_DOCUMENT* document, NUINT section, CFINILIB_SPAN key) {
    for (NUINT index = 0; index < document->entry_count; ++index) {
        const CFINILIB_ENTRY* entry = &document->entries[index];
        if (entry->section == section && span_equal(entry->key, key, FALSE)) return index;
    }
    return document->entry_count;
}

void cfini_document_init(CFINILIB_DOCUMENT* document, CFINILIB_SECTION* sections, CATALYST_NUINT section_capacity, CFINILIB_ENTRY* entries, CATALYST_NUINT entry_capacity, CFINILIB_SECTION_EQUAL section_equal, void* context) {
    document->sections = sections;
    document->section_capacity = section_capacity;
    document->entries = entries;
    document->entry_capacity = entry_capacity;
    document->section_equal = section_equal;
    document->context = context;
    clear_document(document);
}

CATALYST_BOOL cfini_document_find_section(const CFINILIB_DOCUMENT* document, CFINILIB_SPAN name, CATALYST_NUINT* section) {
    for (NUINT index = 0; index < document->section_capacity; ++index) {
        CFINILIB_SPAN candidate = document->sections[index].name;
        if (candidate.length == 0) continue;
        BOOL equal = document->section_equal != 0
            ? document->section_equal(document->context, candidate, name)
            : span_equal(candidate, name, TRUE);
        if (equal) {
            *section = (NUINT) (index + (NUINT) 1);
            return TRUE;
        }
    }
    return FALSE;
}

CATALYST_RESULT cfini_document_add_section(CFINILIB_DOCUMENT* document, CFINILIB_SPAN name, CATALYST_NUINT* section) {
    if (cfini_document_find_section(document, name, section)) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x02, 0x01, 0);
    for (NUINT index = 0; index < document->section_capacity; ++index) {
        if (document->sections[index].name.length != 0) continue;
        document->sections[index].name = name;
        *section = (NUINT) (index + (NUINT) 1);
        return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x02, 0);
    }
    return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x02, 0x03, 0);
}

CATALYST_BOOL cfini_document_remove_section(CFINILIB_DOCUMENT* document, CFINILIB_SPAN name) {
    NUINT section;
    if (!cfini_document_find_section(document, name, &section)) return FALSE;
    NUINT remaining = 0;
    for (NUINT index = 0; index < document->entry_count; ++index) {
        if (document->entries[index].section == section) continue;
        document->entries[remaining++] = document->entries[index];
    }
    document->entry_count = remaining;
    clear_section(&document->sections[section - (NUINT) 1]);
    return TRUE;
}

CATALYST_BOOL cfini_document_find_value(const CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE* value) {
    NUINT index = entry_index(document, section, key);
    if (index == document->entry_count) return FALSE;
    *value = document->entries[index].value;
    return TRUE;
}

CATALYST_RESULT cfini_document_set_value(CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE value) {
    if (value.is_null) {
        value.text.data = 0;
        value.text.length = 0;
    }
    NUINT index = entry_index(document, section, key);
    if (index != document->entry_count) {
        document->entries[index].value = value;
        return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x01, 0);
    }
    if (index == document->entry_capacity) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x03, 0x02, 0);
    CFINILIB_ENTRY entry = { section, key, value };
    document->entries[index] = entry;
    ++document->entry_count;
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x03, 0);
}

CATALYST_BOOL cfini_document_remove_value(CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE* value) {
    NUINT index = entry_index(document, section, key);
    if (index == document->entry_count) return FALSE;
    *value = document->entries[index].value;
    --document->entry_count;
    while (index < document->entry_count) {
        document->entries[index] = document->entries[index + (NUINT) 1];
        ++index;
    }
    return TRUE;
}

CATALYST_RESULT cfini_document_import(CFINILIB_DOCUMENT* document, const CATALYST_BYTE* input, const CFINILIB_RECORD* records, CATALYST_NUINT count, CATALYST_NUINT* record_offset) {
    NUINT section = 0;
    for (NUINT index = 0; index < count; ++index) {
        const CFINILIB_RECORD* record = &records[index];
        CFINILIB_SPAN name = span_from_record(input, record->name_offset, record->name_length);
        if (record->kind == CFINILIB_RECORD_KIND_SECTION) {
            RESULT result = cfini_document_add_section(document, name, &section);
            if (status_code_is_success(result.status)) continue;
            clear_document(document);
            *record_offset = index;
            return RESULT(result.status, 0x04, 0x02, result.detail);
        }
        CFINILIB_VALUE value = { span_from_record(input, record->value_offset, record->value_length), FALSE };
        RESULT result = cfini_document_set_value(document, section, name, value);
        if (!status_code_is_success(result.status)) {
            clear_document(document);
            *record_offset = index;
            return RESULT(result.status, 0x04, 0x03, result.detail);
        }
    }
    *record_offset = count;
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x01, 0);
}

CATALYST_RESULT cfini_document_copy(const CFINILIB_DOCUMENT* source, CFINILIB_DOCUMENT* destination) {
    if (source == destination) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x05, 0x01, 0);
    if (source->entry_count > destination->entry_capacity) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x02, 0);
    NUINT sectionExtent = source->section_capacity;
    while (sectionExtent != 0 && source->sections[sectionExtent - (NUINT) 1].name.length == 0) --sectionExtent;
    if (sectionExtent > destination->section_capacity) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x05, 0x03, 0);
    clear_document(destination);
    for (NUINT index = 0; index < sectionExtent; ++index) destination->sections[index] = source->sections[index];
    for (NUINT index = 0; index < source->entry_count; ++index) destination->entries[index] = source->entries[index];
    destination->entry_count = source->entry_count;
    destination->section_equal = source->section_equal;
    destination->context = source->context;
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x04, 0);
}
