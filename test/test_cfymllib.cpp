#include "cfymllib.hpp"

using namespace catalyst;

static BOOL result_matches(RESULT result, STATUS_CODE status, OPERATION_CODE operation) {
    return result.status == status && result.context == 0x01 && result.operation == operation && result.detail == 0x00 ? TRUE : FALSE;
}

static BOOL span_matches(const YAML_SPAN& actual, const YAML_SPAN& expected) {
    return actual.offset == expected.offset && actual.length == expected.length && actual.style == expected.style ? TRUE : FALSE;
}

static BOOL record_matches(const YAML_RECORD& actual, const YAML_RECORD& expected) {
    return actual.kind == expected.kind && span_matches(actual.key, expected.key) && span_matches(actual.value, expected.value) && actual.first_child == expected.first_child && actual.next_sibling == expected.next_sibling ? TRUE : FALSE;
}

static BOOL check_empty(const BYTE* input, NUINT length) {
    NUINT count = 1;
    NUINT error_offset = CFYMLLIB_NO_RECORD;
    RESULT result = yaml_read(input, length, 0, 0, 0, 0, &count, &error_offset);
    return result_matches(result, STATUS_CODE_SUCCESS, 0x01) && count == 0 && error_offset == length ? TRUE : FALSE;
}

static BOOL check_tree() {
    // Exercise the three line endings, compact mappings, dedents and raw borrowed spans.
    static const char input[] = "\xEF\xBB\xBF" "root:\r\n  - name: 'it''s'\r    empty:\n    quote: \"\"\n  - \nplain: null # note\nutf: \xC3\xA9";
    static const YAML_RECORD expected[] = {
        { YAML_KIND_MAPPING,  { 0, 0, YAML_STYLE_ABSENT }, { 0, 0, YAML_STYLE_ABSENT }, 1, CFYMLLIB_NO_RECORD },
        { YAML_KIND_SEQUENCE, { 3, 4, YAML_STYLE_PLAIN }, { 0, 0, YAML_STYLE_ABSENT }, 2, 7 },
        { YAML_KIND_MAPPING,  { 0, 0, YAML_STYLE_ABSENT }, { 0, 0, YAML_STYLE_ABSENT }, 3, 6 },
        { YAML_KIND_STRING,   { 14, 4, YAML_STYLE_PLAIN }, { 21, 5, YAML_STYLE_SINGLE }, CFYMLLIB_NO_RECORD, 4 },
        { YAML_KIND_EMPTY,    { 32, 5, YAML_STYLE_PLAIN }, { 0, 0, YAML_STYLE_ABSENT }, CFYMLLIB_NO_RECORD, 5 },
        { YAML_KIND_STRING,   { 43, 5, YAML_STYLE_PLAIN }, { 51, 0, YAML_STYLE_DOUBLE }, CFYMLLIB_NO_RECORD, CFYMLLIB_NO_RECORD },
        { YAML_KIND_EMPTY,    { 0, 0, YAML_STYLE_ABSENT }, { 0, 0, YAML_STYLE_ABSENT }, CFYMLLIB_NO_RECORD, CFYMLLIB_NO_RECORD },
        { YAML_KIND_STRING,   { 58, 5, YAML_STYLE_PLAIN }, { 65, 4, YAML_STYLE_PLAIN }, CFYMLLIB_NO_RECORD, 8 },
        { YAML_KIND_STRING,   { 77, 3, YAML_STYLE_PLAIN }, { 82, 2, YAML_STYLE_PLAIN }, CFYMLLIB_NO_RECORD, CFYMLLIB_NO_RECORD }
    };
    YAML_RECORD records[9];
    YAML_FRAME scratch[3];
    NUINT count = 0;
    NUINT error_offset = CFYMLLIB_NO_RECORD;
    RESULT result = yaml_read((const BYTE*) input, sizeof(input) - 1, records, 9, scratch, 3, &count, &error_offset);
    if (!result_matches(result, STATUS_CODE_SUCCESS, 0x01) || count != 9 || error_offset != sizeof(input) - 1) return FALSE;
    for (NUINT i = 0; i < count; ++i) {
        if (!record_matches(records[i], expected[i])) return FALSE;
    }
    return TRUE;
}

struct InvalidYamlTest {
    const char* input;
    NUINT length;
    STATUS_CODE status;
    OPERATION_CODE operation;
    NUINT offset;
    NUINT capacity;
    NUINT depth_capacity;
};

static BOOL check_invalid(const InvalidYamlTest& test) {
    YAML_RECORD records[8];
    YAML_FRAME scratch[3];
    NUINT count = CFYMLLIB_NO_RECORD;
    NUINT error_offset = CFYMLLIB_NO_RECORD;
    RESULT result = cfyml_read((const BYTE*) test.input, test.length, test.capacity == 0 ? 0 : records, test.capacity, test.depth_capacity == 0 ? 0 : scratch, test.depth_capacity, &count, &error_offset);
    return result_matches(result, test.status, test.operation) && count == 0 && error_offset == test.offset ? TRUE : FALSE;
}

int main() {
    static const char blank[] = "\xEF\xBB\xBF" " # comment\r\n  \r\n";
    if (!check_empty(0, 0)) return 1;
    if (!check_empty((const BYTE*) blank, sizeof(blank) - 1)) return 2;
    if (!check_tree()) return 3;

    // Assert every documented error Result, including explicit exclusions of this YAML profile.
    static const InvalidYamlTest invalid[] = {
        { "a: \xE2\x82", 5, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 3, 8, 3 },
        { "a: \xEF\xBB\xBF", 6, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 3, 8, 3 },
        { "a: \0", 4, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x02, 3, 8, 3 },
        { "a: \"x\\", 6, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 5, 8, 3 },
        { "a: 'x", 5, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 3, 8, 3 },
        { "\ta: 1", 5, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x04, 0, 8, 3 },
        { "a:\n  b:\n c: 1", 13, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 9, 8, 3 },
        { "a: 1\n- 2", 8, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 5, 8, 3 },
        { "a: 1\n'a': 2", 11, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x06, 6, 8, 3 },
        { "a: [1]", 6, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 3, 8, 3 },
        { "a: &ref 1", 9, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 3, 8, 3 },
        { "a: *ref", 7, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 3, 8, 3 },
        { "a: !tag 1", 9, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 3, 8, 3 },
        { "a: |\n  x", 8, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 3, 8, 3 },
        { "? key", 5, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 0, 8, 3 },
        { "- - x", 5, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 2, 8, 3 },
        { "---\na: 1", 8, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 0, 8, 3 },
        { "%YAML 1.2", 9, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 0, 8, 3 },
        { "a: \"\\u0041\"", 11, STATUS_CODE_ERROR_NOT_IMPLEMENTED, 0x07, 4, 8, 3 },
        { "a: 1", 4, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08, 0, 0, 3 },
        { "a: 1\nb: 2", 9, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08, 5, 2, 3 },
        { "a: 1", 4, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x09, 0, 8, 0 },
        { "a:\n  b: 1", 9, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x09, 5, 8, 1 }
    };
    for (NUINT i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        if (!check_invalid(invalid[i])) return (int) (4 + i);
    }
    return 0;
}
