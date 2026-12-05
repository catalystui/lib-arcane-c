#include "cftmllib.hpp"

using namespace catalyst;

static BOOL result_matches(RESULT result, STATUS_CODE status, OPERATION_CODE operation) {
    return result.status == status && result.context == 0x01 && result.operation == operation && result.detail == 0x00 ? TRUE : FALSE;
}

static BOOL record_matches(const TOML_RECORD* record, TOML_RECORD_KIND kind, NUINT table_offset, NUINT table_length, NUINT key_offset, NUINT key_length, NUINT value_offset, NUINT value_length) {
    return record->kind == kind && record->table_offset == table_offset && record->table_length == table_length && record->key_offset == key_offset && record->key_length == key_length && record->value_offset == value_offset && record->value_length == value_length ? TRUE : FALSE;
}

static BOOL verify_document() {
    const BYTE input[] = "# comment\r\n"
                         "title = \"caf\xC3\xA9\\n\"\r\n"
                         "[ a . 'b.c' ] # table\r\n"
                         "  flag = false\n"
                         "  Flag = true\n"
                         "  base = 0xDE_AD\n"
                         "  ratio = -1.2e+3\n"
                         "  special = +inf\n"
                         "  meta . \"id\" = 'r#1'\n"
                         "  list = [1, # comment\n    'two', [true,],]";
    const NUINT length = (NUINT) (sizeof(input) - 1);
    TOML_RECORD records[9];
    NUINT count = 0;
    NUINT offset = 0;
    RESULT result = toml_read(input, length, records, 9, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x01) || count != 9 || offset != length) return FALSE;

    if (!record_matches(&records[0], TOML_RECORD_KIND_STRING, 0, 0, 11, 5, 19, 9)) return FALSE;
    if (!record_matches(&records[1], TOML_RECORD_KIND_TABLE, 32, 9, 0, 0, 0, 0)) return FALSE;
    if (!record_matches(&records[2], TOML_RECORD_KIND_BOOLEAN, 32, 9, 55, 4, 62, 5)) return FALSE;
    if (!record_matches(&records[3], TOML_RECORD_KIND_BOOLEAN, 32, 9, 70, 4, 77, 4)) return FALSE;
    if (!record_matches(&records[4], TOML_RECORD_KIND_INTEGER, 32, 9, 84, 4, 91, 7)) return FALSE;
    if (!record_matches(&records[5], TOML_RECORD_KIND_FLOAT, 32, 9, 101, 5, 109, 7)) return FALSE;
    if (!record_matches(&records[6], TOML_RECORD_KIND_FLOAT, 32, 9, 119, 7, 129, 4)) return FALSE;
    if (!record_matches(&records[7], TOML_RECORD_KIND_STRING, 32, 9, 136, 11, 150, 5)) return FALSE;
    return record_matches(&records[8], TOML_RECORD_KIND_ARRAY, 32, 9, 158, 4, 165, (NUINT) (length - 165));
}

static BOOL verify_boundaries() {
    NUINT count = 1;
    NUINT offset = 1;
    RESULT result = cftml_read(0, 0, 0, 0, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x01) || count != 0 || offset != 0) return FALSE;

    const BYTE comment[] = " \t# comment";
    const NUINT commentLength = (NUINT) (sizeof(comment) - 1);
    result = cftml_read(comment, commentLength, 0, 0, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x01) || count != 0 || offset != commentLength) return FALSE;

    const BYTE nested[] = "a=[[[[[[[[[[[[[[[[0]]]]]]]]]]]]]]]]";
    const NUINT nestedLength = (NUINT) (sizeof(nested) - 1);
    TOML_RECORD record;
    result = cftml_read(nested, nestedLength, &record, 1, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x01) || count != 1 || offset != nestedLength) return FALSE;
    if (!record_matches(&record, TOML_RECORD_KIND_ARRAY, 0, 0, 0, 1, 2, (NUINT) (nestedLength - 2))) return FALSE;

    // The byte after the readable extent is not part of the document.
    const BYTE bounded[] = {0x61, 0x3D, 0x30, 0xFF};
    result = cftml_read(bounded, 3, &record, 1, &count, &offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x01) || count != 1 || offset != 3) return FALSE;
    return record_matches(&record, TOML_RECORD_KIND_INTEGER, 0, 0, 0, 1, 2, 1);
}

struct FAILURE_CASE {
    const BYTE* input;
    NUINT length;
    NUINT capacity;
    STATUS_CODE status;
    OPERATION_CODE operation;
    NUINT offset;
};

#define FAILURE(input, capacity, status, operation, offset) { (const BYTE*) input, (NUINT) (sizeof(input) - 1), capacity, status, operation, offset }

int main() {
    if (!verify_document()) return 1;
    if (!verify_boundaries()) return 2;

    const FAILURE_CASE cases[] = {
        FAILURE("a=1\nb=\"\xC3", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 7),
        FAILURE("a=\"\xC0\xAF\"", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 3),
        FAILURE("a=\"\0\"", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 3),
        FAILURE("a=1\r", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 3),
        FAILURE("a=1\n[", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 5),
        FAILURE("[[a]]", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 1),
        FAILURE("[a", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 2),
        FAILURE("a 1", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x04, 2),
        FAILURE("\"a\\t\"=1", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x04, 3),
        FAILURE("a=", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 2),
        FAILURE("a=[1,", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 5),
        FAILURE("a=\"x", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 4),
        FAILURE("a={b=1}", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 2),
        FAILURE("a=[[[[[[[[[[[[[[[[[0]]]]]]]]]]]]]]]]]", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 18),
        FAILURE("a=012", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x06, 3),
        FAILURE("a=2026-12-05", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x06, 6),
        FAILURE("a=1\n  'a'=2", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07, 6),
        FAILURE("a=1\n[a.b]", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07, 4),
        FAILURE("[a]\n[\"a\"]", 2, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07, 4),
        FAILURE("a=0", 0, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08, 0),
        FAILURE("a=0\n\t[b]", 1, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08, 5)
    };
    for (NUINT index = 0; index < (NUINT) (sizeof(cases) / sizeof(cases[0])); ++index) {
        const FAILURE_CASE* test = &cases[index];
        TOML_RECORD records[2];
        NUINT count = 3;
        NUINT offset = test->length;
        RESULT result = cftml_read(test->input, test->length, test->capacity == 0 ? 0 : records, test->capacity, &count, &offset);
        if (!result_matches(result, test->status, test->operation) || count != 0 || offset != test->offset) return (int) (index + 3);
    }
    return 0;
}

#undef FAILURE
