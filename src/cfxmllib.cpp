#include "cfxmllib.hpp"
#include "cattelib.h"

using namespace catalyst;

enum {
    READ_OK          = 0x01,
    READ_ENCODING    = 0x02,
    READ_SYNTAX      = 0x03,
    READ_UNSUPPORTED = 0x04,
    READ_CAPACITY    = 0x05
};

struct XML_READER {
    const BYTE* input;
    NUINT length;
    XML_RECORD* records;
    NUINT capacity;
    NUINT position;
    NUINT count;
    NUINT error;
    NUINT element;
    BOOL root;
};

static BOOL is_space(BYTE value) {
    return value == 0x09 || value == 0x0A || value == 0x0D || value == 0x20 ? TRUE : FALSE;
}

static BOOL is_alpha(BYTE value) {
    return (value >= 0x41 && value <= 0x5A) || (value >= 0x61 && value <= 0x7A) ? TRUE : FALSE;
}

static BOOL is_digit(BYTE value) {
    return value >= 0x30 && value <= 0x39 ? TRUE : FALSE;
}

static BOOL is_name_start(BYTE value) {
    return is_alpha(value) || value == 0x5F ? TRUE : FALSE;
}

static BOOL is_name_unit(BYTE value) {
    return is_name_start(value) || is_digit(value) || value == 0x2D || value == 0x2E ? TRUE : FALSE;
}

static BOOL at(const XML_READER* reader, BYTE value) {
    return reader->position < reader->length && reader->input[reader->position] == value ? TRUE : FALSE;
}

static BOOL begins(const XML_READER* reader, UTF8 token) {
    NUINT position = reader->position;
    while (*token != 0) {
        if (position == reader->length || reader->input[position] != *token) return FALSE;
        ++position;
        ++token;
    }
    return TRUE;
}

static BOOL equals(const BYTE* input, NUINT begin, NUINT end, UTF8 token) {
    while (begin < end && *token != 0) {
        if (input[begin] != *token) return FALSE;
        ++begin;
        ++token;
    }
    return begin == end && *token == 0 ? TRUE : FALSE;
}

static void skip_space(XML_READER* reader) {
    while (reader->position < reader->length && is_space(reader->input[reader->position])) ++reader->position;
}

static BYTE fail(XML_READER* reader, BYTE operation, NUINT offset) {
    reader->error = offset;
    return operation;
}

static BYTE append(XML_READER* reader, XML_RECORD_KIND kind, NUINT parent, NUINT name_offset, NUINT name_length, NUINT value_offset, NUINT value_length, NUINT position) {
    if (reader->count == reader->capacity) return fail(reader, READ_CAPACITY, position);
    XML_RECORD* record = reader->records + reader->count;
    record->kind = kind;
    record->parent = parent;
    record->name_offset = name_offset;
    record->name_length = name_length;
    record->value_offset = value_offset;
    record->value_length = value_length;
    ++reader->count;
    return READ_OK;
}

static BOOL legal_scalar(const CODEPOINT* value) {
#if CATALYST_SUPPORTS_32BIT
    return value->value != (UINT) 0xFFFEu && value->value != (UINT) 0xFFFFu ? TRUE : FALSE;
#else
    return value->byte0 != 0 || value->byte1 != 0 || value->byte2 != 0xFF || value->byte3 < 0xFE ? TRUE : FALSE;
#endif
}

static NUINT utf8_width(const BYTE* input, NUINT length, NUINT position) {
    BYTE value = input[position];
    if (value < 0x80) return value >= 0x20 || is_space(value) ? (NUINT) 1 : (NUINT) 0;

    BYTE encoded[5] = { 0, 0, 0, 0, 0 };
    NUINT available = (NUINT) (length - position);
    NUINT copied = available < (NUINT) 4 ? available : (NUINT) 4;
    for (NUINT index = 0; index < copied; ++index) encoded[index] = input[position + index];

    CODEPOINT scalar;
    NUINT consumed = 0;
    RESULT result = catte_utf8_decode(encoded, &scalar, &consumed);
    if (!status_code_is_success(result.status) || consumed == 0 || consumed > copied) return 0;
    return legal_scalar(&scalar) ? consumed : (NUINT) 0;
}

/* Compare significant ASCII digits with a bound in the same radix. */
static BOOL digits_at_most(const BYTE* input, NUINT begin, NUINT end, UTF8 bound, NUINT bound_length) {
    NUINT count = (NUINT) (end - begin);
    if (count != bound_length) return count < bound_length ? TRUE : FALSE;
    for (NUINT index = 0; index < count; ++index) {
        BYTE digit = input[begin + index];
        if (digit >= 0x61 && digit <= 0x66) digit = (BYTE) (digit - (BYTE) 0x20);
        if (digit != bound[index]) return digit < bound[index] ? TRUE : FALSE;
    }
    return TRUE;
}

static BOOL numeric_reference(const BYTE* input, NUINT begin, NUINT end, BOOL hexadecimal) {
    while (begin < end && input[begin] == 0x30) ++begin;
    if (begin == end) return FALSE;

    if (hexadecimal) {
        if (equals(input, begin, end, (UTF8) "9") || equals(input, begin, end, (UTF8) "A") || equals(input, begin, end, (UTF8) "a") || equals(input, begin, end, (UTF8) "D") || equals(input, begin, end, (UTF8) "d")) return TRUE;
        if (digits_at_most(input, begin, end, (UTF8) "1F", 2)) return FALSE;
        if (digits_at_most(input, begin, end, (UTF8) "D7FF", 4)) return TRUE;
        if (digits_at_most(input, begin, end, (UTF8) "DFFF", 4)) return FALSE;
        if (digits_at_most(input, begin, end, (UTF8) "FFFD", 4)) return TRUE;
        if (digits_at_most(input, begin, end, (UTF8) "FFFF", 4)) return FALSE;
        return digits_at_most(input, begin, end, (UTF8) "10FFFF", 6);
    }

    if (equals(input, begin, end, (UTF8) "9") || equals(input, begin, end, (UTF8) "10") || equals(input, begin, end, (UTF8) "13")) return TRUE;
    if (digits_at_most(input, begin, end, (UTF8) "31", 2)) return FALSE;
    if (digits_at_most(input, begin, end, (UTF8) "55295", 5)) return TRUE;
    if (digits_at_most(input, begin, end, (UTF8) "57343", 5)) return FALSE;
    if (digits_at_most(input, begin, end, (UTF8) "65533", 5)) return TRUE;
    if (digits_at_most(input, begin, end, (UTF8) "65535", 5)) return FALSE;
    return digits_at_most(input, begin, end, (UTF8) "1114111", 7);
}

static BYTE read_reference(XML_READER* reader) {
    NUINT start = reader->position++;
    if (at(reader, 0x23)) {
        ++reader->position;
        BOOL hexadecimal = at(reader, 0x78);
        if (hexadecimal) ++reader->position;
        NUINT digits = reader->position;
        while (reader->position < reader->length) {
            BYTE value = reader->input[reader->position];
            if (!is_digit(value) && (!hexadecimal || !((value >= 0x41 && value <= 0x46) || (value >= 0x61 && value <= 0x66)))) break;
            ++reader->position;
        }
        if (!at(reader, 0x3B) || !numeric_reference(reader->input, digits, reader->position, hexadecimal)) return fail(reader, READ_SYNTAX, start);
    } else {
        NUINT name = reader->position;
        while (reader->position < reader->length && is_alpha(reader->input[reader->position])) ++reader->position;
        NUINT end = reader->position;
        if (!at(reader, 0x3B)) return fail(reader, READ_SYNTAX, start);
        if (!equals(reader->input, name, end, (UTF8) "amp") && !equals(reader->input, name, end, (UTF8) "lt") && !equals(reader->input, name, end, (UTF8) "gt") && !equals(reader->input, name, end, (UTF8) "apos") && !equals(reader->input, name, end, (UTF8) "quot")) return fail(reader, READ_SYNTAX, start);
    }
    ++reader->position;
    return READ_OK;
}

static BYTE read_name(XML_READER* reader) {
    NUINT begin = reader->position;
    while (reader->position < reader->length) {
        BYTE value = reader->input[reader->position];
        if (value == 0x3A || value >= 0x80) return fail(reader, READ_UNSUPPORTED, reader->position);
        if (reader->position == begin ? !is_name_start(value) : !is_name_unit(value)) break;
        ++reader->position;
    }
    if (reader->position == begin) return fail(reader, READ_SYNTAX, begin);
    return READ_OK;
}

static BYTE read_attribute_value(XML_READER* reader, NUINT* begin, NUINT* end) {
    skip_space(reader);
    if (!at(reader, 0x3D)) return fail(reader, READ_SYNTAX, reader->position);
    ++reader->position;
    skip_space(reader);
    if (!at(reader, 0x22) && !at(reader, 0x27)) return fail(reader, READ_SYNTAX, reader->position);
    BYTE quote = reader->input[reader->position++];
    *begin = reader->position;

    while (reader->position < reader->length && !at(reader, quote)) {
        if (at(reader, 0x3C)) return fail(reader, READ_SYNTAX, reader->position);
        if (at(reader, 0x26)) {
            BYTE result = read_reference(reader);
            if (result != READ_OK) return result;
        } else {
            ++reader->position;
        }
    }
    if (reader->position == reader->length) return fail(reader, READ_SYNTAX, reader->position);
    *end = reader->position++;
    return READ_OK;
}

static BYTE read_declaration(XML_READER* reader) {
    reader->position += (NUINT) 5;
    NUINT begin = reader->position;
    skip_space(reader);
    if (reader->position == begin || !begins(reader, (UTF8) "version")) return fail(reader, READ_UNSUPPORTED, begin);
    reader->position += (NUINT) 7;
    NUINT end;
    BYTE result = read_attribute_value(reader, &begin, &end);
    if (result != READ_OK) return result;
    if (!equals(reader->input, begin, end, (UTF8) "1.0")) return fail(reader, READ_UNSUPPORTED, begin);

    NUINT previous = reader->position;
    skip_space(reader);
    if (reader->position != previous && begins(reader, (UTF8) "encoding")) {
        reader->position += (NUINT) 8;
        result = read_attribute_value(reader, &begin, &end);
        if (result != READ_OK) return result;
        if (end - begin != (NUINT) 5 || (reader->input[begin] != 0x55 && reader->input[begin] != 0x75) || (reader->input[begin + 1] != 0x54 && reader->input[begin + 1] != 0x74) || (reader->input[begin + 2] != 0x46 && reader->input[begin + 2] != 0x66) || reader->input[begin + 3] != 0x2D || reader->input[begin + 4] != 0x38) return fail(reader, READ_UNSUPPORTED, begin);
        previous = reader->position;
        skip_space(reader);
    }
    if (reader->position != previous && begins(reader, (UTF8) "standalone")) {
        reader->position += (NUINT) 10;
        result = read_attribute_value(reader, &begin, &end);
        if (result != READ_OK) return result;
        if (!equals(reader->input, begin, end, (UTF8) "yes") && !equals(reader->input, begin, end, (UTF8) "no")) return fail(reader, READ_SYNTAX, begin);
        skip_space(reader);
    }
    if (!begins(reader, (UTF8) "?>")) return fail(reader, READ_SYNTAX, reader->position);
    reader->position += (NUINT) 2;
    return READ_OK;
}

static BOOL same_name(const XML_READER* reader, const XML_RECORD* record, NUINT name_offset, NUINT name_length) {
    if (record->name_length != name_length) return FALSE;
    for (NUINT index = 0; index < name_length; ++index) {
        if (reader->input[record->name_offset + index] != reader->input[name_offset + index]) return FALSE;
    }
    return TRUE;
}

static BYTE read_start(XML_READER* reader) {
    NUINT start = reader->position++;
    NUINT name = reader->position;
    BYTE result = read_name(reader);
    if (result != READ_OK) return result;
    if (reader->element == CFXMLLIB_NO_PARENT && reader->root) return fail(reader, READ_SYNTAX, start);
    NUINT index = reader->count;
    result = append(reader, XML_RECORD_KIND_START, reader->element, name, (NUINT) (reader->position - name), 0, 0, start);
    if (result != READ_OK) return result;
    if (reader->element == CFXMLLIB_NO_PARENT) reader->root = TRUE;
    NUINT attribute = reader->count;

    for (;;) {
        NUINT previous = reader->position;
        skip_space(reader);
        if (at(reader, 0x3E)) {
            ++reader->position;
            reader->element = index;
            return READ_OK;
        }
        if (begins(reader, (UTF8) "/>")) {
            reader->position += (NUINT) 2;
            reader->records[index].kind = XML_RECORD_KIND_EMPTY;
            return READ_OK;
        }
        if (previous == reader->position) return fail(reader, READ_SYNTAX, reader->position);

        name = reader->position;
        result = read_name(reader);
        if (result != READ_OK) return result;
        NUINT length = (NUINT) (reader->position - name);
        if (equals(reader->input, name, reader->position, (UTF8) "xmlns")) return fail(reader, READ_UNSUPPORTED, name);
        for (NUINT prior = attribute; prior < reader->count; ++prior) {
            if (same_name(reader, &reader->records[prior], name, length)) return fail(reader, READ_SYNTAX, name);
        }
        NUINT value;
        NUINT value_end;
        result = read_attribute_value(reader, &value, &value_end);
        if (result != READ_OK) return result;
        result = append(reader, XML_RECORD_KIND_ATTRIBUTE, index, name, length, value, (NUINT) (value_end - value), name);
        if (result != READ_OK) return result;
    }
}

static BYTE read_end(XML_READER* reader) {
    NUINT start = reader->position;
    if (reader->element == CFXMLLIB_NO_PARENT) return fail(reader, READ_SYNTAX, start);
    reader->position += (NUINT) 2;
    NUINT name = reader->position;
    BYTE result = read_name(reader);
    if (result != READ_OK) return result;
    NUINT length = (NUINT) (reader->position - name);
    XML_RECORD* element = &reader->records[reader->element];
    if (!same_name(reader, element, name, length)) return fail(reader, READ_SYNTAX, name);
    skip_space(reader);
    if (!at(reader, 0x3E)) return fail(reader, READ_SYNTAX, reader->position);
    ++reader->position;
    result = append(reader, XML_RECORD_KIND_END, reader->element, name, length, 0, 0, start);
    if (result != READ_OK) return result;
    reader->element = element->parent;
    return READ_OK;
}

static BYTE read_comment(XML_READER* reader) {
    NUINT start = reader->position;
    reader->position += (NUINT) 4;
    NUINT value = reader->position;
    while (reader->position < reader->length && !begins(reader, (UTF8) "--")) ++reader->position;
    if (!begins(reader, (UTF8) "-->")) return fail(reader, READ_SYNTAX, reader->position);
    NUINT length = (NUINT) (reader->position - value);
    reader->position += (NUINT) 3;
    return append(reader, XML_RECORD_KIND_COMMENT, reader->element, 0, 0, value, length, start);
}

static BYTE read_cdata(XML_READER* reader) {
    NUINT start = reader->position;
    if (reader->element == CFXMLLIB_NO_PARENT) return fail(reader, READ_SYNTAX, start);
    reader->position += (NUINT) 9;
    NUINT value = reader->position;
    while (reader->position < reader->length && !begins(reader, (UTF8) "]]>")) ++reader->position;
    if (reader->position == reader->length) return fail(reader, READ_SYNTAX, reader->position);
    NUINT length = (NUINT) (reader->position - value);
    reader->position += (NUINT) 3;
    return append(reader, XML_RECORD_KIND_CDATA, reader->element, 0, 0, value, length, start);
}

static BYTE read_text(XML_READER* reader) {
    NUINT value = reader->position;
    while (reader->position < reader->length && !at(reader, 0x3C)) {
        if (begins(reader, (UTF8) "]]>")) return fail(reader, READ_SYNTAX, reader->position);
        if (at(reader, 0x26)) {
            BYTE result = read_reference(reader);
            if (result != READ_OK) return result;
        } else {
            ++reader->position;
        }
    }
    return append(reader, XML_RECORD_KIND_TEXT, reader->element, 0, 0, value, (NUINT) (reader->position - value), value);
}

static BYTE read_document(XML_READER* reader) {
    if (reader->length >= (NUINT) 3 && reader->input[0] == 0xEF && reader->input[1] == 0xBB && reader->input[2] == 0xBF) reader->position = 3;
    if (begins(reader, (UTF8) "<?xml")) {
        BYTE result = read_declaration(reader);
        if (result != READ_OK) return result;
    }
    while (reader->position < reader->length) {
        if (reader->element == CFXMLLIB_NO_PARENT) {
            skip_space(reader);
            if (reader->position == reader->length) break;
        }
        BYTE result;
        if (begins(reader, (UTF8) "<!--")) result = read_comment(reader);
        else if (begins(reader, (UTF8) "<![CDATA[")) result = read_cdata(reader);
        else if (begins(reader, (UTF8) "</")) result = read_end(reader);
        else if (begins(reader, (UTF8) "<!") || begins(reader, (UTF8) "<?")) return fail(reader, READ_UNSUPPORTED, reader->position);
        else if (at(reader, 0x3C)) result = read_start(reader);
        else if (reader->element == CFXMLLIB_NO_PARENT) return fail(reader, READ_SYNTAX, reader->position);
        else result = read_text(reader);
        if (result != READ_OK) return result;
    }
    if (!reader->root || reader->element != CFXMLLIB_NO_PARENT) return fail(reader, READ_SYNTAX, reader->position);
    return READ_OK;
}

CATALYST_RESULT cfxml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFXMLLIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset) {
    *count = 0;
    NUINT position = 0;
    while (position < length) {
        NUINT width = utf8_width(input, length, position);
        if (width == 0) {
            *error_offset = position;
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, READ_ENCODING, 0);
        }
        position += width;
    }

    XML_READER reader = { input, length, records, capacity, 0, 0, 0, CFXMLLIB_NO_PARENT, FALSE };
    BYTE operation = read_document(&reader);
    *error_offset = reader.error;
    switch (operation) {
        case READ_OK:
            *count = reader.count;
            *error_offset = length;
            return RESULT(STATUS_CODE_SUCCESS, 0x01, READ_OK, 0);
        case READ_UNSUPPORTED:
            return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x01, READ_UNSUPPORTED, 0);
        case READ_CAPACITY:
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, READ_CAPACITY, 0);
        default:
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, READ_SYNTAX, 0);
    }
}
