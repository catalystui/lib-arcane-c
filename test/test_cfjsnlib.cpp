#include "cfjsnlib.hpp"

using namespace catalyst;

static BOOL result_matches(RESULT result, BYTE status, BYTE operation, BYTE detail) {
    return result.status == status && result.context == 0x01 && result.operation == operation && result.detail == detail ? TRUE : FALSE;
}

static BOOL record_matches(const JSON_RECORD* actual, const JSON_RECORD* expected) {
    return actual->kind == expected->kind && actual->depth == expected->depth &&
        actual->name_offset == expected->name_offset && actual->name_length == expected->name_length &&
        actual->value_offset == expected->value_offset && actual->value_length == expected->value_length ? TRUE : FALSE;
}

static BOOL rejects(const BYTE* input, NUINT length, JSON_OPTIONS options, JSON_RECORD* records, NUINT capacity, JSON_FRAME* frames, NUINT frame_capacity, BYTE status, BYTE operation, BYTE detail, NUINT expected_offset) {
    NUINT count = 0xFF;
    NUINT offset = 0xFF;
    RESULT result = cfjsn_read(input, length, options, records, capacity, frames, frame_capacity, &count, &offset);
    return result_matches(result, status, operation, detail) && count == 0 && offset == expected_offset ? TRUE : FALSE;
}

int main() {
    JSON_RECORD records[10];
    JSON_FRAME frames[2];
    NUINT count = 0;
    NUINT offset = 0;

    // Records retain full spans, duplicate names, empty names, and preorder depths.
    const char object[] = " {\"x\":[true,false,null,-1.5e+2,\"\\uD83D\\uDE00\"],\"x\":{},\"\":[]} ";
    const JSON_RECORD expected[] = {
        { JSON_RECORD_KIND_OBJECT, 0, 0, 0, 1, 59 },
        { JSON_RECORD_KIND_ARRAY, 1, 2, 3, 6, 40 },
        { JSON_RECORD_KIND_TRUE, 2, 0, 0, 7, 4 },
        { JSON_RECORD_KIND_FALSE, 2, 0, 0, 12, 5 },
        { JSON_RECORD_KIND_NULL, 2, 0, 0, 18, 4 },
        { JSON_RECORD_KIND_NUMBER, 2, 0, 0, 23, 7 },
        { JSON_RECORD_KIND_STRING, 2, 0, 0, 31, 14 },
        { JSON_RECORD_KIND_OBJECT, 1, 47, 3, 51, 2 },
        { JSON_RECORD_KIND_ARRAY, 1, 54, 2, 57, 2 }
    };
    const NUINT expectedCount = (NUINT) (sizeof(expected) / sizeof(expected[0]));
    const NUINT objectLength = (NUINT) (sizeof(object) - 1);
    records[expectedCount] = expected[0];
    RESULT result = json_read((const BYTE*) object, objectLength, JSON_OPTIONS_JSON, records, expectedCount, frames, 2, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x09, 0) || count != expectedCount || offset != objectLength) return 1;
    for (NUINT index = 0; index < count; ++index) {
        if (!record_matches(&records[index], &expected[index])) return 2;
    }
    if (!record_matches(&records[expectedCount], &expected[0])) return 3;

    // A nonterminated UTF-8 scalar value needs no traversal scratch.
    const BYTE unicode[] = { 0x22, 0xF0, 0x9F, 0x98, 0x80, 0x22 };
    const JSON_RECORD scalar = { JSON_RECORD_KIND_STRING, 0, 0, 0, 0, 6 };
    result = cfjsn_read(unicode, (NUINT) sizeof(unicode), CFJSNLIB_OPTIONS_JSON, records, 1, 0, 0, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x09, 0) || count != 1 || offset != sizeof(unicode) || !record_matches(&records[0], &scalar)) return 4;

    const char comments[] = "/*lead*/[1,// note\r\n2]/*end*/";
    const NUINT commentsLength = (NUINT) (sizeof(comments) - 1);
    const JSON_RECORD array = { JSON_RECORD_KIND_ARRAY, 0, 0, 0, 8, 14 };
    result = cfjsn_read((const BYTE*) comments, commentsLength, CFJSNLIB_OPTIONS_JSONC, records, 3, frames, 1, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x09, 0) || count != 3 || offset != commentsLength || !record_matches(&records[0], &array)) return 5;

    const JSON_OPTIONS trailing = (JSON_OPTIONS) (JSON_OPTIONS_JSONC | JSON_OPTIONS_TRAILING_COMMAS);
    const char trailingArray[] = "[1,/*tail*/]";
    result = cfjsn_read((const BYTE*) trailingArray, (NUINT) (sizeof(trailingArray) - 1), trailing, records, 2, frames, 1, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x09, 0) || count != 2 || offset != 12 || records[0].value_length != 12) return 6;
    const char trailingObject[] = "{\"a\":1,}";
    result = cfjsn_read((const BYTE*) trailingObject, (NUINT) (sizeof(trailingObject) - 1), trailing, records, 2, frames, 1, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x09, 0) || count != 2 || offset != 8 || records[0].value_length != 8) return 7;

    if (!rejects(unicode, (NUINT) sizeof(unicode), JSON_OPTIONS_TRAILING_COMMAS, records, 1, 0, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x01, 2, 0)) return 8;
    if (!rejects(unicode, (NUINT) sizeof(unicode), JSON_OPTIONS_JSON, 0, 0, 0, 0, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0B, 0, 0)) return 9;
    records[1] = expected[0];
    if (!rejects((const BYTE*) "[0]", 3, JSON_OPTIONS_JSON, records, 1, frames, 1, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0B, 0, 1)) return 10;
    if (!record_matches(&records[1], &expected[0])) return 11;
    if (!rejects((const BYTE*) "[]", 2, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0C, 0, 0)) return 12;
    if (!rejects((const BYTE*) "[[]]", 4, JSON_OPTIONS_JSON, records, 2, frames, 1, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0C, 0, 1)) return 13;

    // The declared extent governs parsing, even with readable bytes beyond it.
    if (!rejects((const BYTE*) "true", 3, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 3)) return 14;
    if (!rejects(0, 0, JSON_OPTIONS_JSON, 0, 0, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 0)) return 15;
    const BYTE truncated[] = { 0x22, 0xF0, 0x9F };
    if (!rejects(truncated, (NUINT) sizeof(truncated), JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 1)) return 16;
    const BYTE malformed[] = { 0x22, 0xE2, 0x28, 0xA1, 0x22 };
    if (!rejects(malformed, (NUINT) sizeof(malformed), JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 1)) return 17;
    const BYTE bom[] = { 0xEF, 0xBB, 0xBF, 0x30 };
    if (!rejects(bom, (NUINT) sizeof(bom), JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 0)) return 18;

    if (!rejects((const BYTE*) comments, commentsLength, JSON_OPTIONS_JSON, records, 3, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 0)) return 19;
    if (!rejects((const BYTE*) trailingArray, (NUINT) (sizeof(trailingArray) - 1), JSON_OPTIONS_JSONC, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 11)) return 20;
    if (!rejects((const BYTE*) trailingObject, (NUINT) (sizeof(trailingObject) - 1), JSON_OPTIONS_JSONC, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x04, 0, 7)) return 21;
    if (!rejects((const BYTE*) "[,]", 3, trailing, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 1)) return 22;
    if (!rejects((const BYTE*) "/*x", 3, JSON_OPTIONS_JSONC, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 0, 3)) return 23;
    if (!rejects((const BYTE*) "[0 1]", 5, JSON_OPTIONS_JSON, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 0, 3)) return 24;
    if (!rejects((const BYTE*) "{x:0}", 5, JSON_OPTIONS_JSON, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x04, 0, 1)) return 25;
    if (!rejects((const BYTE*) "{\"a\" /*", 7, JSON_OPTIONS_JSONC, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0, 7)) return 26;
    if (!rejects((const BYTE*) "{\"a\" 0}", 7, JSON_OPTIONS_JSON, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x06, 0, 5)) return 27;
    if (!rejects((const BYTE*) "{\"a\": /*", 8, JSON_OPTIONS_JSONC, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07, 0, 8)) return 28;
    if (!rejects((const BYTE*) "0 true", 6, JSON_OPTIONS_JSON, records, 2, frames, 1, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0, 2)) return 29;
    if (!rejects((const BYTE*) "\"\\uD800\"", 8, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 1)) return 30;
    if (!rejects((const BYTE*) "\"\\uDC00\"", 8, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 1)) return 31;
    if (!rejects((const BYTE*) "\"\\uD800\\u1234\"", 14, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 7)) return 32;
    if (!rejects((const BYTE*) "\"\\u12", 5, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 5)) return 33;
    if (!rejects((const BYTE*) "01", 2, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 1)) return 34;
    if (!rejects((const BYTE*) "1.", 2, JSON_OPTIONS_JSON, records, 1, 0, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0, 2)) return 35;
    return 0;
}
