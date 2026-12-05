#include "cfymllib.hpp"
#include "cattelib.h"

using namespace catalyst;

enum {
    PARSE_OK = 0x00,
    PARSE_TEXT = 0x01,
    PARSE_SYNTAX = 0x02,
    PARSE_LAYOUT = 0x03,
    PARSE_DUPLICATE = 0x04,
    PARSE_UNSUPPORTED = 0x05,
    PARSE_RECORD_CAPACITY = 0x06,
    PARSE_DEPTH_CAPACITY = 0x07
};

struct PARSER {
    const BYTE* input;
    NUINT length;
    NUINT cursor;
    CFYMLLIB_RECORD* records;
    NUINT capacity;
    NUINT written;
    CFYMLLIB_FRAME* scratch;
    NUINT depth_capacity;
    NUINT depth;
    NUINT error;
};

static BOOL horizontal_space(BYTE value) {
    return value == (BYTE) 0x20 || value == (BYTE) 0x09 ? TRUE : FALSE;
}

static NUINT skip_space(const BYTE* input, NUINT begin, NUINT end) {
    while (begin < end && horizontal_space(input[begin])) ++begin;
    return begin;
}

static BOOL indicator(const BYTE* input, NUINT offset, NUINT end, BYTE value) {
    if (offset >= end || input[offset] != value) return FALSE;
    NUINT next = (NUINT) (offset + (NUINT) 1);
    return next == end || horizontal_space(input[next]) ? TRUE : FALSE;
}

static BOOL decode_bounded(const BYTE* input, NUINT available, NUINT* used) {
    CATALYST_UTF8_CODE_UNIT encoded[5] = { 0, 0, 0, 0, 0 };
    NUINT width = available < (NUINT) 4 ? available : (NUINT) 4;
    for (NUINT index = 0; index < width; ++index) encoded[index] = input[index];
    CODEPOINT codepoint;
    RESULT result = catte_utf8_decode(encoded, &codepoint, used);
    if (!status_code_is_success(result.status) || *used > width) return FALSE;
    if (encoded[0] == (BYTE) 0xC2 && encoded[1] >= (BYTE) 0x80 && encoded[1] <= (BYTE) 0x9F && encoded[1] != (BYTE) 0x85) return FALSE;
    if (encoded[0] == (BYTE) 0xEF && encoded[1] == (BYTE) 0xBF && encoded[2] >= (BYTE) 0xBE) return FALSE;
    if (encoded[0] == (BYTE) 0xEF && encoded[1] == (BYTE) 0xBB && encoded[2] == (BYTE) 0xBF) return FALSE;
    return TRUE;
}

static BYTE line_extent(PARSER* parser, NUINT* start, NUINT* end) {
    const BYTE* input = parser->input;
    NUINT cursor = parser->cursor;
    *start = cursor;
    while (cursor < parser->length) {
        BYTE value = input[cursor];
        if (value == (BYTE) 0x0A || value == (BYTE) 0x0D) break;
        if (value < (BYTE) 0x80) {
            if ((value < (BYTE) 0x20 && value != (BYTE) 0x09) || value == (BYTE) 0x7F) {
                parser->error = cursor;
                return PARSE_TEXT;
            }
            ++cursor;
        } else {
            NUINT used;
            if (!decode_bounded(input + cursor, (NUINT) (parser->length - cursor), &used)) {
                parser->error = cursor;
                return PARSE_TEXT;
            }
            cursor += used;
        }
    }
    *end = cursor;
    if (cursor < parser->length) {
        BYTE separator = input[cursor++];
        if (separator == (BYTE) 0x0D && cursor < parser->length && input[cursor] == (BYTE) 0x0A) ++cursor;
    }
    parser->cursor = cursor;
    return PARSE_OK;
}

static BOOL escaped_byte(BYTE code, BYTE* value) {
    switch (code) {
        case 0x22:
        case 0x2F:
        case 0x5C: *value = code; return TRUE;
        case 0x6E: *value = (BYTE) 0x0A; return TRUE;
        case 0x72: *value = (BYTE) 0x0D; return TRUE;
        case 0x74: *value = (BYTE) 0x09; return TRUE;
        default: return FALSE;
    }
}

static BYTE scalar(PARSER* parser, NUINT begin, NUINT end, CFYMLLIB_SPAN* span, NUINT* colon) {
    const BYTE* input = parser->input;
    *colon = end;
    span->offset = 0;
    span->length = 0;
    span->style = CFYMLLIB_STYLE_ABSENT;
    if (begin == end || input[begin] == (BYTE) 0x23) return PARSE_OK;
    parser->error = begin;
    BYTE first = input[begin];
    if (first == (BYTE) 0x27 || first == (BYTE) 0x22) {
        NUINT cursor = (NUINT) (begin + (NUINT) 1);
        NUINT content = cursor;
        while (cursor < end) {
            BYTE value = input[cursor++];
            if (value == first) {
                if (first == (BYTE) 0x27 && cursor < end && input[cursor] == first) {
                    ++cursor;
                    continue;
                }
                span->offset = content;
                span->length = (NUINT) (cursor - content - (NUINT) 1);
                span->style = first == (BYTE) 0x27 ? CFYMLLIB_STYLE_SINGLE : CFYMLLIB_STYLE_DOUBLE;
                NUINT next = skip_space(input, cursor, end);
                if (next == end || (next != cursor && input[next] == (BYTE) 0x23)) return PARSE_OK;
                if (indicator(input, next, end, (BYTE) 0x3A)) {
                    *colon = next;
                    return PARSE_OK;
                }
                parser->error = next;
                return PARSE_SYNTAX;
            }
            if (first == (BYTE) 0x22 && value == (BYTE) 0x5C) {
                parser->error = (NUINT) (cursor - (NUINT) 1);
                if (cursor == end) return PARSE_SYNTAX;
                BYTE decoded;
                if (!escaped_byte(input[cursor++], &decoded)) return PARSE_UNSUPPORTED;
            }
        }
        parser->error = begin;
        return PARSE_SYNTAX;
    }

    switch (first) {
        case 0x21: case 0x25: case 0x26: case 0x2A: case 0x2C: case 0x3E:
        case 0x40: case 0x5B: case 0x5D: case 0x60: case 0x7B: case 0x7C: case 0x7D:
            return PARSE_UNSUPPORTED;
    }
    if (indicator(input, begin, end, (BYTE) 0x2D) || indicator(input, begin, end, (BYTE) 0x3A) || indicator(input, begin, end, (BYTE) 0x3F)) return PARSE_UNSUPPORTED;
    if (end - begin >= (NUINT) 3 && ((first == (BYTE) 0x2D && input[begin + (NUINT) 1] == first && indicator(input, begin + (NUINT) 2, end, first)) || (first == (BYTE) 0x2E && input[begin + (NUINT) 1] == first && indicator(input, begin + (NUINT) 2, end, first)))) return PARSE_UNSUPPORTED;

    NUINT cursor = begin;
    while (cursor < end) {
        if (indicator(input, cursor, end, (BYTE) 0x3A)) {
            *colon = cursor;
            break;
        }
        if (input[cursor] == (BYTE) 0x23 && cursor > begin && horizontal_space(input[cursor - (NUINT) 1])) break;
        ++cursor;
    }
    while (cursor > begin && horizontal_space(input[cursor - (NUINT) 1])) --cursor;
    span->offset = begin;
    span->length = (NUINT) (cursor - begin);
    span->style = CFYMLLIB_STYLE_PLAIN;
    return PARSE_OK;
}

static BYTE scalar_byte(const BYTE* input, const CFYMLLIB_SPAN* span, NUINT* cursor) {
    BYTE value = input[span->offset + *cursor];
    ++*cursor;
    if (span->style == CFYMLLIB_STYLE_SINGLE && value == (BYTE) 0x27) ++*cursor;
    if (span->style == CFYMLLIB_STYLE_DOUBLE && value == (BYTE) 0x5C) {
        BYTE code = input[span->offset + *cursor];
        ++*cursor;
        escaped_byte(code, &value);
    }
    return value;
}

static BOOL scalar_equal(const BYTE* input, const CFYMLLIB_SPAN* a, const CFYMLLIB_SPAN* b) {
    NUINT left = 0;
    NUINT right = 0;
    while (left < a->length && right < b->length) {
        BYTE left_byte = scalar_byte(input, a, &left);
        if (left_byte != scalar_byte(input, b, &right)) return FALSE;
    }
    return left == a->length && right == b->length ? TRUE : FALSE;
}

static BYTE push_frame(PARSER* parser, NUINT record, NUINT indent) {
    if (parser->depth == parser->depth_capacity) return PARSE_DEPTH_CAPACITY;
    CFYMLLIB_FRAME* frame = &parser->scratch[parser->depth++];
    frame->record = record;
    frame->indent = indent;
    frame->last_child = CFYMLLIB_NO_RECORD;
    return PARSE_OK;
}

static BYTE append_node(PARSER* parser, CFYMLLIB_FRAME* parent, CFYMLLIB_KIND kind, CFYMLLIB_SPAN key, CFYMLLIB_SPAN value, NUINT* index) {
    if (parser->written == parser->capacity) return PARSE_RECORD_CAPACITY;
    *index = parser->written++;
    CFYMLLIB_RECORD* record = &parser->records[*index];
    record->kind = kind;
    record->key = key;
    record->value = value;
    record->first_child = CFYMLLIB_NO_RECORD;
    record->next_sibling = CFYMLLIB_NO_RECORD;
    if (parent != 0) {
        if (parent->last_child == CFYMLLIB_NO_RECORD) parser->records[parent->record].first_child = *index;
        else parser->records[parent->last_child].next_sibling = *index;
        parent->last_child = *index;
    }
    return PARSE_OK;
}

static BYTE mapping_entry(PARSER* parser, CFYMLLIB_FRAME* frame, CFYMLLIB_SPAN key, NUINT key_begin, NUINT colon, NUINT end) {
    parser->error = key_begin;
    if (key.style == CFYMLLIB_STYLE_ABSENT || colon == end) return PARSE_SYNTAX;
#if TARGET_SIZEOF_VOID_P > 1
    if (colon - key_begin > (NUINT) 1024) {
        NUINT scalars = 0;
        for (NUINT cursor = key_begin; cursor < colon; ++cursor) {
            if ((parser->input[cursor] & (BYTE) 0xC0) != (BYTE) 0x80 && ++scalars > (NUINT) 1024) return PARSE_SYNTAX;
        }
    }
#endif
    parser->error = key.offset;
    NUINT prior = parser->records[frame->record].first_child;
    while (prior != CFYMLLIB_NO_RECORD) {
        if (scalar_equal(parser->input, &key, &parser->records[prior].key)) return PARSE_DUPLICATE;
        prior = parser->records[prior].next_sibling;
    }
    CFYMLLIB_SPAN value;
    NUINT value_begin = skip_space(parser->input, (NUINT) (colon + (NUINT) 1), end);
    NUINT delimiter;
    BYTE result = scalar(parser, value_begin, end, &value, &delimiter);
    if (result != PARSE_OK) return result;
    if (delimiter != end) {
        parser->error = delimiter;
        return PARSE_SYNTAX;
    }
    parser->error = key.offset;
    NUINT index;
    return append_node(parser, frame, value.style == CFYMLLIB_STYLE_ABSENT ? CFYMLLIB_KIND_EMPTY : CFYMLLIB_KIND_STRING, key, value, &index);
}

static BYTE process_line(PARSER* parser, NUINT start, NUINT begin, NUINT end) {
    const BYTE* input = parser->input;
    NUINT indent = (NUINT) (begin - start);
    BOOL sequence = indicator(input, begin, end, (BYTE) 0x2D);
    CFYMLLIB_KIND kind = sequence ? CFYMLLIB_KIND_SEQUENCE : CFYMLLIB_KIND_MAPPING;
    CFYMLLIB_SPAN absent = { 0, 0, CFYMLLIB_STYLE_ABSENT };
    NUINT index;
    parser->error = begin;
    if (parser->depth == 0) {
        if (indent != 0) return PARSE_LAYOUT;
        BYTE result = append_node(parser, 0, kind, absent, absent, &index);
        if (result != PARSE_OK) return result;
        result = push_frame(parser, index, indent);
        if (result != PARSE_OK) return result;
    } else {
        CFYMLLIB_FRAME* frame = &parser->scratch[parser->depth - (NUINT) 1];
        if (indent > frame->indent) {
            index = frame->last_child;
            if (index == CFYMLLIB_NO_RECORD || parser->records[index].kind != CFYMLLIB_KIND_EMPTY) return PARSE_LAYOUT;
            BYTE result = push_frame(parser, index, indent);
            if (result != PARSE_OK) return result;
            parser->records[index].kind = kind;
        } else {
            while (indent < frame->indent) {
                --parser->depth;
                frame = &parser->scratch[parser->depth - (NUINT) 1];
            }
            if (indent != frame->indent) return PARSE_LAYOUT;
        }
    }
    CFYMLLIB_FRAME* frame = &parser->scratch[parser->depth - (NUINT) 1];
    if (parser->records[frame->record].kind != kind) return PARSE_LAYOUT;

    CFYMLLIB_SPAN token;
    NUINT colon;
    NUINT token_begin = sequence ? skip_space(input, (NUINT) (begin + (NUINT) 1), end) : begin;
    BYTE result = scalar(parser, token_begin, end, &token, &colon);
    if (result != PARSE_OK) return result;
    if (!sequence) return mapping_entry(parser, frame, token, token_begin, colon, end);
    parser->error = begin;
    if (colon != end) {
        for (NUINT space = (NUINT) (begin + (NUINT) 1); space < token_begin; ++space) {
            if (input[space] == (BYTE) 0x09) {
                parser->error = space;
                return PARSE_LAYOUT;
            }
        }
        result = append_node(parser, frame, CFYMLLIB_KIND_MAPPING, absent, absent, &index);
        if (result != PARSE_OK) return result;
        result = push_frame(parser, index, (NUINT) (token_begin - start));
        if (result != PARSE_OK) return result;
        return mapping_entry(parser, &parser->scratch[parser->depth - (NUINT) 1], token, token_begin, colon, end);
    }
    return append_node(parser, frame, token.style == CFYMLLIB_STYLE_ABSENT ? CFYMLLIB_KIND_EMPTY : CFYMLLIB_KIND_STRING, absent, token, &index);
}

CATALYST_RESULT cfyml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFYMLLIB_RECORD* records, CATALYST_NUINT capacity, CFYMLLIB_FRAME* scratch, CATALYST_NUINT depth_capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset) {
    PARSER parser = { input, length, 0, records, capacity, 0, scratch, depth_capacity, 0, 0 };
    *count = 0;
    if (length >= (NUINT) 3 && input[0] == (BYTE) 0xEF && input[1] == (BYTE) 0xBB && input[2] == (BYTE) 0xBF) parser.cursor = 3;
    while (parser.cursor < length) {
        NUINT start;
        NUINT end;
        BYTE result = line_extent(&parser, &start, &end);
        if (result == PARSE_OK) {
            NUINT begin = start;
            while (begin < end && input[begin] == (BYTE) 0x20) ++begin;
            if (begin == end || input[begin] == (BYTE) 0x23) continue;
            if (input[begin] == (BYTE) 0x09) {
                *error_offset = begin;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x04, 0);
            }
            result = process_line(&parser, start, begin, end);
        }
        if (result != PARSE_OK) {
            *error_offset = parser.error;
            switch (result) {
                case PARSE_TEXT: return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x02, 0);
                case PARSE_SYNTAX: return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x03, 0);
                case PARSE_LAYOUT: return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x05, 0);
                case PARSE_DUPLICATE: return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x06, 0);
                case PARSE_UNSUPPORTED: return RESULT(STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x01, 0x07, 0);
                case PARSE_RECORD_CAPACITY: return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x08, 0);
                case PARSE_DEPTH_CAPACITY: return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x09, 0);
            }
        }
    }
    *count = parser.written;
    *error_offset = length;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x01, 0);
}
