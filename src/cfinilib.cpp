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
