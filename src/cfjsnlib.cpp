#include "cfjsnlib.hpp"
#include "cattelib.h"

using namespace catalyst;

enum {
    FRAME_FIRST,
    FRAME_AFTER_VALUE,
    FRAME_AFTER_COMMA
};

enum {
    ESCAPE_SCALAR,
    ESCAPE_HIGH_SURROGATE,
    ESCAPE_LOW_SURROGATE
};

static BOOL byte_is_digit(BYTE value) {
    return value >= (BYTE) 0x30 && value <= (BYTE) 0x39 ? TRUE : FALSE;
}

static BOOL byte_is_hex_digit(BYTE value) {
    return byte_is_digit(value) || (value >= (BYTE) 0x41 && value <= (BYTE) 0x46) || (value >= (BYTE) 0x61 && value <= (BYTE) 0x66) ? TRUE : FALSE;
}

static BOOL utf8_advance(const BYTE* input, NUINT length, NUINT* cursor) {
    // The Core decoder may look ahead; bound it to one candidate sequence.
    CATALYST_UTF8_CODE_UNIT encoded[5] = { 0, 0, 0, 0, 0 };
    NUINT start = *cursor;
    NUINT available = (NUINT) (length - start);
    NUINT width = available < (NUINT) 4 ? available : (NUINT) 4;
    for (NUINT index = 0; index < width; ++index) encoded[index] = input[start + index];
    CODEPOINT codepoint;
    NUINT consumed;
    RESULT result = catte_utf8_decode(encoded, &codepoint, &consumed);
    if (!status_code_is_success(result.status) || consumed > width) return FALSE;
    *cursor += consumed;
    return TRUE;
}

static BOOL skip_layout(const BYTE* input, NUINT length, CFJSNLIB_OPTIONS options, NUINT* cursor) {
    while (*cursor < length) {
        BYTE value = input[*cursor];
        if (value == (BYTE) 0x20 || value == (BYTE) 0x09 || value == (BYTE) 0x0A || value == (BYTE) 0x0D) {
            ++*cursor;
            continue;
        }
        if (!(options & CFJSNLIB_OPTIONS_JSONC) || value != (BYTE) 0x2F || length - *cursor < (NUINT) 2) return TRUE;
        BYTE second = input[*cursor + (NUINT) 1];
        if (second != (BYTE) 0x2F && second != (BYTE) 0x2A) return TRUE;
        *cursor += (NUINT) 2;
        while (*cursor < length) {
            value = input[*cursor];
            if (second == (BYTE) 0x2F && (value == (BYTE) 0x0A || value == (BYTE) 0x0D)) break;
            if (second == (BYTE) 0x2A && value == (BYTE) 0x2A && length - *cursor >= (NUINT) 2 && input[*cursor + (NUINT) 1] == (BYTE) 0x2F) break;
            if (value < (BYTE) 0x80) {
                ++*cursor;
            } else if (!utf8_advance(input, length, cursor)) {
                return FALSE;
            }
        }
        if (second == (BYTE) 0x2A) {
            if (*cursor == length) return FALSE;
            *cursor += (NUINT) 2;
        }
    }
    return TRUE;
}

static BOOL read_escape_hex(const BYTE* input, NUINT length, NUINT* cursor, BYTE* kind) {
    NUINT start = *cursor;
    for (BYTE index = 0; index < (BYTE) 4; ++index) {
        if (*cursor == length || !byte_is_hex_digit(input[*cursor])) return FALSE;
        ++*cursor;
    }
    *kind = ESCAPE_SCALAR;
    BYTE first = input[start];
    BYTE second = input[start + (NUINT) 1];
    if (first == (BYTE) 0x44 || first == (BYTE) 0x64) {
        if (second == (BYTE) 0x38 || second == (BYTE) 0x39 || second == (BYTE) 0x41 || second == (BYTE) 0x42 || second == (BYTE) 0x61 || second == (BYTE) 0x62) {
            *kind = ESCAPE_HIGH_SURROGATE;
        } else if ((second >= (BYTE) 0x43 && second <= (BYTE) 0x46) || (second >= (BYTE) 0x63 && second <= (BYTE) 0x66)) {
            *kind = ESCAPE_LOW_SURROGATE;
        }
    }
    return TRUE;
}

static BOOL read_string(const BYTE* input, NUINT length, NUINT* cursor) {
    if (*cursor == length || input[*cursor] != (BYTE) 0x22) return FALSE;
    ++*cursor;
    while (*cursor < length) {
        BYTE value = input[*cursor];
        if (value == (BYTE) 0x22) {
            ++*cursor;
            return TRUE;
        }
        if (value < (BYTE) 0x20) return FALSE;
        if (value >= (BYTE) 0x80) {
            if (!utf8_advance(input, length, cursor)) return FALSE;
            continue;
        }
        NUINT escape = *cursor;
        ++*cursor;
        if (value != (BYTE) 0x5C) continue;
        if (*cursor == length) return FALSE;
        switch (input[*cursor]) {
            case 0x22: case 0x5C: case 0x2F: case 0x62: case 0x66: case 0x6E: case 0x72: case 0x74:
                ++*cursor;
                break;
            case 0x75: {
                ++*cursor;
                BYTE kind;
                if (!read_escape_hex(input, length, cursor, &kind)) return FALSE;
                if (kind == ESCAPE_LOW_SURROGATE) {
                    *cursor = escape;
                    return FALSE;
                }
                if (kind != ESCAPE_HIGH_SURROGATE) break;
                if (length - *cursor < (NUINT) 2 || input[*cursor] != (BYTE) 0x5C || input[*cursor + (NUINT) 1] != (BYTE) 0x75) {
                    *cursor = escape;
                    return FALSE;
                }
                NUINT second = *cursor;
                *cursor += (NUINT) 2;
                if (!read_escape_hex(input, length, cursor, &kind)) return FALSE;
                if (kind != ESCAPE_LOW_SURROGATE) {
                    *cursor = second;
                    return FALSE;
                }
                break;
            }
            default:
                return FALSE;
        }
    }
    return FALSE;
}

static BOOL read_number(const BYTE* input, NUINT length, NUINT* cursor) {
    if (input[*cursor] == (BYTE) 0x2D) ++*cursor;
    if (*cursor == length || !byte_is_digit(input[*cursor])) return FALSE;
    if (input[*cursor] == (BYTE) 0x30) {
        ++*cursor;
        if (*cursor < length && byte_is_digit(input[*cursor])) return FALSE;
    } else {
        do {
            ++*cursor;
        } while (*cursor < length && byte_is_digit(input[*cursor]));
    }
    if (*cursor < length && input[*cursor] == (BYTE) 0x2E) {
        ++*cursor;
        if (*cursor == length || !byte_is_digit(input[*cursor])) return FALSE;
        do {
            ++*cursor;
        } while (*cursor < length && byte_is_digit(input[*cursor]));
    }
    if (*cursor < length && (input[*cursor] == (BYTE) 0x45 || input[*cursor] == (BYTE) 0x65)) {
        ++*cursor;
        if (*cursor < length && (input[*cursor] == (BYTE) 0x2B || input[*cursor] == (BYTE) 0x2D)) ++*cursor;
        if (*cursor == length || !byte_is_digit(input[*cursor])) return FALSE;
        do {
            ++*cursor;
        } while (*cursor < length && byte_is_digit(input[*cursor]));
    }
    return TRUE;
}

static BOOL read_literal(const BYTE* input, NUINT length, NUINT* cursor, const BYTE* literal, BYTE width) {
    for (BYTE index = 0; index < width; ++index) {
        if (*cursor == length || input[*cursor] != literal[index]) return FALSE;
        ++*cursor;
    }
    return TRUE;
}

static CFJSNLIB_RECORD_KIND read_value(const BYTE* input, NUINT length, NUINT* cursor) {
    if (*cursor == length) return 0;
    switch (input[*cursor]) {
        case 0x7B: ++*cursor; return CFJSNLIB_RECORD_KIND_OBJECT;
        case 0x5B: ++*cursor; return CFJSNLIB_RECORD_KIND_ARRAY;
        case 0x22: return read_string(input, length, cursor) ? CFJSNLIB_RECORD_KIND_STRING : 0;
        case 0x74: {
            const BYTE literal[] = { 0x74, 0x72, 0x75, 0x65 };
            return read_literal(input, length, cursor, literal, 4) ? CFJSNLIB_RECORD_KIND_TRUE : 0;
        }
        case 0x66: {
            const BYTE literal[] = { 0x66, 0x61, 0x6C, 0x73, 0x65 };
            return read_literal(input, length, cursor, literal, 5) ? CFJSNLIB_RECORD_KIND_FALSE : 0;
        }
        case 0x6E: {
            const BYTE literal[] = { 0x6E, 0x75, 0x6C, 0x6C };
            return read_literal(input, length, cursor, literal, 4) ? CFJSNLIB_RECORD_KIND_NULL : 0;
        }
        default:
            if (input[*cursor] != (BYTE) 0x2D && !byte_is_digit(input[*cursor])) return 0;
            return read_number(input, length, cursor) ? CFJSNLIB_RECORD_KIND_NUMBER : 0;
    }
}

CATALYST_RESULT cfjsn_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFJSNLIB_OPTIONS options, CFJSNLIB_RECORD* records, CATALYST_NUINT capacity, CFJSNLIB_FRAME* frames, CATALYST_NUINT frame_capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset) {
    *count = 0;
    *error_offset = 0;
    if (options != CFJSNLIB_OPTIONS_JSON && options != CFJSNLIB_OPTIONS_JSONC && options != (CFJSNLIB_OPTIONS_JSONC | CFJSNLIB_OPTIONS_TRAILING_COMMAS)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x01, 0x01, 2);
    NUINT cursor = 0;
    NUINT written = 0;
    NUINT depth = 0;
    while (TRUE) {
        if (!skip_layout(input, length, options, &cursor)) {
            *error_offset = cursor;
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x02, 0);
        }
        NUINT nameOffset = 0;
        NUINT nameLength = 0;
        if (depth != 0) {
            CFJSNLIB_FRAME* frame = &frames[depth - (NUINT) 1];
            CFJSNLIB_RECORD* parent = &records[frame->record_index];
            BOOL object = parent->kind == CFJSNLIB_RECORD_KIND_OBJECT ? TRUE : FALSE;
            BYTE close = object ? (BYTE) 0x7D : (BYTE) 0x5D;
            if (cursor < length && input[cursor] == close && (frame->state != FRAME_AFTER_COMMA || (options & CFJSNLIB_OPTIONS_TRAILING_COMMAS))) {
                ++cursor;
                parent->value_length = (NUINT) (cursor - parent->value_offset);
                --depth;
                continue;
            }
            if (frame->state == FRAME_AFTER_VALUE) {
                if (cursor == length || input[cursor] != (BYTE) 0x2C) {
                    *error_offset = cursor;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x03, 0);
                }
                ++cursor;
                frame->state = FRAME_AFTER_COMMA;
                continue;
            }
            if (object) {
                nameOffset = cursor;
                if (!read_string(input, length, &cursor)) {
                    *error_offset = cursor;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x04, 0);
                }
                nameLength = (NUINT) (cursor - nameOffset);
                if (!skip_layout(input, length, options, &cursor)) {
                    *error_offset = cursor;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x05, 0);
                }
                if (cursor == length || input[cursor] != (BYTE) 0x3A) {
                    *error_offset = cursor;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x06, 0);
                }
                ++cursor;
                if (!skip_layout(input, length, options, &cursor)) {
                    *error_offset = cursor;
                    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x07, 0);
                }
            }
            frame->state = FRAME_AFTER_VALUE;
        } else if (written != 0) {
            if (cursor != length) {
                *error_offset = cursor;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x08, 0);
            }
            *count = written;
            *error_offset = length;
            return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x09, 0);
        }
        NUINT start = cursor;
        CFJSNLIB_RECORD_KIND kind = read_value(input, length, &cursor);
        if (kind == 0) {
            *error_offset = cursor;
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x0A, 0);
        }
        if (written == capacity) {
            *error_offset = start;
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x0B, 0);
        }
        if (kind == CFJSNLIB_RECORD_KIND_OBJECT || kind == CFJSNLIB_RECORD_KIND_ARRAY) {
            if (depth == frame_capacity) {
                *error_offset = start;
                return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x0C, 0);
            }
            frames[depth].record_index = written;
            frames[depth].state = FRAME_FIRST;
        }
        CFJSNLIB_RECORD* record = &records[written++];
        record->kind = kind;
        record->depth = depth;
        record->name_offset = nameOffset;
        record->name_length = nameLength;
        record->value_offset = start;
        record->value_length = (NUINT) (cursor - start);
        if (kind == CFJSNLIB_RECORD_KIND_OBJECT || kind == CFJSNLIB_RECORD_KIND_ARRAY) ++depth;
    }
}
