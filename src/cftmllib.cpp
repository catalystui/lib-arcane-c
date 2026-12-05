#include "cftmllib.hpp"
#include "cattelib.h"

using namespace catalyst;

enum {
    TAB = 0x09, LF = 0x0A, CR = 0x0D, SPACE = 0x20, DOUBLE_QUOTE = 0x22, HASH = 0x23,
    SINGLE_QUOTE = 0x27, PLUS = 0x2B, COMMA = 0x2C, MINUS = 0x2D, DOT = 0x2E, ZERO = 0x30,
    EQUALS = 0x3D, OPEN = 0x5B, BACKSLASH = 0x5C, CLOSE = 0x5D, UNDERSCORE = 0x5F
};

enum {
    DIFFERENT = 0, EQUAL = 1, LEFT_PREFIX = 2, RIGHT_PREFIX = 3
};

struct SPAN {
    NUINT start;
    NUINT end;
};

struct READER {
    const BYTE* input;
    NUINT end;
    NUINT at;
};

struct PATH {
    READER scope;
    READER key;
};

static BYTE peek(const READER* reader) {
    return reader->at < reader->end ? reader->input[reader->at] : (BYTE) 0;
}

static BOOL consume(READER* reader, BYTE expected) {
    if (peek(reader) != expected) return FALSE;
    ++reader->at;
    return TRUE;
}

static void skip_space(READER* reader) {
    while (peek(reader) == TAB || peek(reader) == SPACE) ++reader->at;
}

static void skip_comment(READER* reader) {
    if (consume(reader, HASH)) {
        while (reader->at < reader->end && peek(reader) != LF && peek(reader) != CR) ++reader->at;
    }
}

static BOOL consume_newline(READER* reader) {
    if (consume(reader, CR)) return consume(reader, LF);
    return consume(reader, LF);
}

static void skip_array_space(READER* reader) {
    for (;;) {
        skip_space(reader);
        skip_comment(reader);
        if (!consume_newline(reader)) return;
    }
}

static BYTE hex_digit(BYTE value) {
    if (value >= ZERO && value <= 0x39) return (BYTE) (value - ZERO);
    if (value >= 0x41 && value <= 0x46) return (BYTE) (value - 0x41 + 10);
    if (value >= 0x61 && value <= 0x66) return (BYTE) (value - 0x61 + 10);
    return (BYTE) 0xFF;
}

static BOOL string_escape(READER* reader) {
    BYTE command = peek(reader);
    if (command == 0) return FALSE;
    ++reader->at;
    if (command == DOUBLE_QUOTE || command == BACKSLASH || command == 0x62 || command == 0x74 || command == 0x6E || command == 0x66 || command == 0x72) return TRUE;
    if (command != 0x75 && command != 0x55) return FALSE;
    BYTE digits[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    BYTE index = command == 0x75 ? (BYTE) 4 : (BYTE) 0;
    while (index < 8) {
        BYTE digit = hex_digit(peek(reader));
        if (digit > 15) return FALSE;
        digits[index++] = digit;
        ++reader->at;
    }
    if (digits[0] != 0 || digits[1] != 0 || digits[2] > 1 || (digits[2] == 1 && digits[3] != 0)) return FALSE;
    if (digits[2] == 0 && digits[3] == 0 && digits[4] == 13 && digits[5] >= 8) return FALSE;
    return TRUE;
}

static BOOL read_string(READER* reader, BOOL key) {
    BYTE quote = peek(reader);
    ++reader->at;
    while (reader->at < reader->end) {
        BYTE value = peek(reader);
        if (value == LF || value == CR) return FALSE;
        ++reader->at;
        if (value == quote) return TRUE;
        if (value == BACKSLASH && quote == DOUBLE_QUOTE) {
            if (key || !string_escape(reader)) return FALSE;
        }
    }
    return FALSE;
}

static BOOL bare_key_byte(BYTE value) {
    return (value >= 0x41 && value <= 0x5A) || (value >= 0x61 && value <= 0x7A) || (value >= ZERO && value <= 0x39) || value == UNDERSCORE || value == MINUS ? TRUE : FALSE;
}

static BOOL read_key(READER* reader, SPAN* key) {
    key->start = reader->at;
    for (;;) {
        BYTE value = peek(reader);
        if (value == SINGLE_QUOTE || value == DOUBLE_QUOTE) {
            if (!read_string(reader, TRUE)) return FALSE;
        } else {
            if (!bare_key_byte(value)) return FALSE;
            while (bare_key_byte(peek(reader))) ++reader->at;
        }
        key->end = reader->at;
        skip_space(reader);
        if (!consume(reader, DOT)) return TRUE;
        skip_space(reader);
    }
}

static BOOL read_digits(READER* reader, BYTE radix, BOOL leading_zero_allowed) {
    BYTE first = hex_digit(peek(reader));
    if (first >= radix) return FALSE;
    ++reader->at;
    if (first == 0 && !leading_zero_allowed) return TRUE;
    for (;;) {
        if (consume(reader, UNDERSCORE)) {
            if (hex_digit(peek(reader)) >= radix) return FALSE;
        } else if (hex_digit(peek(reader)) >= radix) {
            return TRUE;
        }
        ++reader->at;
    }
}

static BOOL consume_three(READER* reader, BYTE first, BYTE second, BYTE third) {
    return consume(reader, first) && consume(reader, second) && consume(reader, third) ? TRUE : FALSE;
}

static CFTMLLIB_RECORD_KIND read_number(READER* reader) {
    BOOL signedValue = consume(reader, PLUS) || consume(reader, MINUS) ? TRUE : FALSE;
    BYTE first = peek(reader);
    if (first == 0x69) return consume_three(reader, 0x69, 0x6E, 0x66) ? CFTMLLIB_RECORD_KIND_FLOAT : 0;
    if (first == 0x6E) return consume_three(reader, 0x6E, 0x61, 0x6E) ? CFTMLLIB_RECORD_KIND_FLOAT : 0;
    if (!signedValue && first == ZERO && reader->end - reader->at >= (NUINT) 2) {
        BYTE prefix = reader->input[reader->at + (NUINT) 1];
        BYTE radix = prefix == 0x78 ? (BYTE) 16 : prefix == 0x6F ? (BYTE) 8 : prefix == 0x62 ? (BYTE) 2 : (BYTE) 0;
        if (radix != 0) {
            reader->at += (NUINT) 2;
            return read_digits(reader, radix, TRUE) ? CFTMLLIB_RECORD_KIND_INTEGER : 0;
        }
    }
    if (!read_digits(reader, 10, FALSE)) return 0;
    CFTMLLIB_RECORD_KIND kind = CFTMLLIB_RECORD_KIND_INTEGER;
    if (consume(reader, DOT)) {
        if (!read_digits(reader, 10, TRUE)) return 0;
        kind = CFTMLLIB_RECORD_KIND_FLOAT;
    }
    if (consume(reader, 0x65) || consume(reader, 0x45)) {
        if (!consume(reader, PLUS)) consume(reader, MINUS);
        if (!read_digits(reader, 10, TRUE)) return 0;
        kind = CFTMLLIB_RECORD_KIND_FLOAT;
    }
    return kind;
}

static CFTMLLIB_RECORD_KIND read_value(READER* reader, BYTE depth) {
    BYTE value = peek(reader);
    if (value == DOUBLE_QUOTE || value == SINGLE_QUOTE) return read_string(reader, FALSE) ? CFTMLLIB_RECORD_KIND_STRING : 0;
    if (value == 0x74) return consume_three(reader, 0x74, 0x72, 0x75) && consume(reader, 0x65) ? CFTMLLIB_RECORD_KIND_BOOLEAN : 0;
    if (value == 0x66) return consume_three(reader, 0x66, 0x61, 0x6C) && consume(reader, 0x73) && consume(reader, 0x65) ? CFTMLLIB_RECORD_KIND_BOOLEAN : 0;
    if (value != OPEN) return read_number(reader);
    if (depth == 16) return 0;
    ++reader->at;
    skip_array_space(reader);
    while (!consume(reader, CLOSE)) {
        if (read_value(reader, (BYTE) (depth + 1)) == 0) return 0;
        skip_array_space(reader);
        if (consume(reader, CLOSE)) break;
        if (!consume(reader, COMMA)) return 0;
        skip_array_space(reader);
    }
    return CFTMLLIB_RECORD_KIND_ARRAY;
}

static BOOL path_segment(PATH* path, SPAN* name) {
    READER* reader = path->scope.at < path->scope.end ? &path->scope : &path->key;
    if (reader->at == reader->end) return FALSE;
    name->start = reader->at;
    BYTE value = peek(reader);
    if (value == SINGLE_QUOTE || value == DOUBLE_QUOTE) {
        ++name->start;
        ++reader->at;
        while (peek(reader) != value) ++reader->at;
        name->end = reader->at;
        ++reader->at;
    } else {
        while (bare_key_byte(peek(reader))) ++reader->at;
        name->end = reader->at;
    }
    skip_space(reader);
    if (consume(reader, DOT)) skip_space(reader);
    return TRUE;
}

static BYTE path_relation(const BYTE* input, const CFTMLLIB_RECORD* left, const CFTMLLIB_RECORD* right) {
    PATH a = { {input, (NUINT) (left->table_offset + left->table_length), left->table_offset}, {input, (NUINT) (left->key_offset + left->key_length), left->key_offset} };
    PATH b = { {input, (NUINT) (right->table_offset + right->table_length), right->table_offset}, {input, (NUINT) (right->key_offset + right->key_length), right->key_offset} };
    for (;;) {
        SPAN x;
        SPAN y;
        BOOL aMore = path_segment(&a, &x);
        BOOL bMore = path_segment(&b, &y);
        if (!aMore) return bMore ? LEFT_PREFIX : EQUAL;
        if (!bMore) return RIGHT_PREFIX;
        if (x.end - x.start != y.end - y.start) return DIFFERENT;
        while (x.start < x.end) {
            if (input[x.start++] != input[y.start++]) return DIFFERENT;
        }
    }
}

static BOOL paths_conflict(const BYTE* input, const CFTMLLIB_RECORD* record, const CFTMLLIB_RECORD* previous) {
    BYTE relation = path_relation(input, record, previous);
    if (relation == EQUAL) return TRUE;
    if (relation == DIFFERENT) return FALSE;
    if (relation == RIGHT_PREFIX) {
        if (previous->kind != CFTMLLIB_RECORD_KIND_TABLE) return TRUE;
        if (record->kind == CFTMLLIB_RECORD_KIND_TABLE) return FALSE;
        CFTMLLIB_RECORD scope = *record;
        scope.key_offset = 0;
        scope.key_length = 0;
        return path_relation(input, &scope, previous) == LEFT_PREFIX ? TRUE : FALSE;
    }
    if (record->kind != CFTMLLIB_RECORD_KIND_TABLE) return TRUE;
    if (previous->kind == CFTMLLIB_RECORD_KIND_TABLE) return FALSE;
    CFTMLLIB_RECORD scope = *previous;
    scope.key_offset = 0;
    scope.key_length = 0;
    return path_relation(input, &scope, record) == LEFT_PREFIX ? TRUE : FALSE;
}

static BOOL validate_utf8(const BYTE* input, NUINT length, NUINT* error) {
    NUINT position = 0;
    while (position < length) {
        BYTE value = input[position];
        if (value < (BYTE) 0x80) {
            if ((value < SPACE && value != TAB && value != LF && value != CR) || value == (BYTE) 0x7F || (value == CR && (length - position < (NUINT) 2 || input[position + (NUINT) 1] != LF))) {
                *error = position;
                return FALSE;
            }
            ++position;
            continue;
        }
        CATALYST_UTF8_CODE_UNIT bounded[5] = {0, 0, 0, 0, 0};
        NUINT available = (NUINT) (length - position);
        NUINT lookahead = available < (NUINT) 4 ? available : (NUINT) 4;
        for (NUINT index = 0; index < lookahead; ++index) bounded[index] = input[position + index];
        NUINT consumed;
        CODEPOINT codepoint;
        RESULT decode = catte_utf8_decode(bounded, &codepoint, &consumed);
        if (!status_code_is_success(decode.status) || consumed > lookahead) {
            *error = position;
            return FALSE;
        }
        position += consumed;
    }
    return TRUE;
}

CATALYST_RESULT cftml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFTMLLIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset) {
    *count = 0;
    if (!validate_utf8(input, length, error_offset)) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x02, 0);

    READER reader = { input, length, 0 };
    NUINT written = 0;
    NUINT tableOffset = 0;
    NUINT tableLength = 0;
    while (reader.at < reader.end) {
        skip_space(&reader);
        skip_comment(&reader);
        if (consume_newline(&reader)) continue;
        if (reader.at == reader.end) break;

        NUINT begin = reader.at;
        CFTMLLIB_RECORD record = { 0, 0, 0, 0, 0, 0, 0 };
        SPAN key;
        if (consume(&reader, OPEN)) {
            skip_space(&reader);
            if (!read_key(&reader, &key) || !consume(&reader, CLOSE)) {
                *error_offset = reader.at;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x03, 0);
            }
            tableOffset = key.start;
            tableLength = (NUINT) (key.end - key.start);
            record.kind = CFTMLLIB_RECORD_KIND_TABLE;
        } else {
            if (!read_key(&reader, &key) || !consume(&reader, EQUALS)) {
                *error_offset = reader.at;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x04, 0);
            }
            record.key_offset = key.start;
            record.key_length = (NUINT) (key.end - key.start);
            skip_space(&reader);
            record.value_offset = reader.at;
            record.kind = read_value(&reader, 0);
            if (record.kind == 0) {
                *error_offset = reader.at;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x05, 0);
            }
            record.value_length = (NUINT) (reader.at - record.value_offset);
        }
        record.table_offset = tableOffset;
        record.table_length = tableLength;
        skip_space(&reader);
        skip_comment(&reader);
        if (reader.at < reader.end && !consume_newline(&reader)) {
            *error_offset = reader.at;
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x06, 0);
        }
        for (NUINT previous = 0; previous < written; ++previous) {
            if (paths_conflict(input, &record, &records[previous])) {
                *error_offset = begin;
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x07, 0);
            }
        }
        if (written == capacity) {
            *error_offset = begin;
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x08, 0);
        }
        records[written++] = record;
    }
    *error_offset = length;
    *count = written;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x01, 0);
}
