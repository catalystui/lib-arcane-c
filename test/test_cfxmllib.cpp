#include "cfxmllib.hpp"

using namespace catalyst;

static BOOL matches_result(const RESULT* result, BYTE status, BYTE operation) {
    return result->status == status && result->context == 0x01 && result->operation == operation && result->detail == 0;
}

static BOOL matches_record(const XML_RECORD* record, const XML_RECORD* expected) {
    return record->kind == expected->kind && record->parent == expected->parent && record->name_offset == expected->name_offset && record->name_length == expected->name_length && record->value_offset == expected->value_offset && record->value_length == expected->value_length;
}

static BOOL matches_failure(const BYTE* input, NUINT length, NUINT capacity, BYTE status, BYTE operation, NUINT expected_offset) {
    XML_RECORD records[12];
    NUINT count = CATALYST_NUINT_MAX;
    NUINT offset = CATALYST_NUINT_MAX;
    RESULT result = cfxml_read(input, length, capacity == 0 ? 0 : records, capacity, &count, &offset);
    return matches_result(&result, status, operation) && count == 0 && offset == expected_offset;
}

int main() {
    /* Include a BOM, declaration, nested mixed content, and raw source spans. */
    const BYTE document[] = "\xEF\xBB\xBF<?xml version='1.0' encoding='UTF-8' standalone='yes'?><!--top--><root a='&amp;'><node empty=\"\"/><child>t&#65;&#x1F600;&lt;&gt;&apos;&quot;\xC3\xA9\r\n<![CDATA[<raw>&]]><!--in--></child></root>";
    const XML_RECORD expected[] = {
        { XML_RECORD_KIND_COMMENT, CFXMLLIB_NO_PARENT, 0, 0, 62, 3 },
        { XML_RECORD_KIND_START, CFXMLLIB_NO_PARENT, 69, 4, 0, 0 },
        { XML_RECORD_KIND_ATTRIBUTE, 1, 74, 1, 77, 5 },
        { XML_RECORD_KIND_EMPTY, 1, 85, 4, 0, 0 },
        { XML_RECORD_KIND_ATTRIBUTE, 3, 90, 5, 97, 0 },
        { XML_RECORD_KIND_START, 1, 101, 5, 0, 0 },
        { XML_RECORD_KIND_TEXT, 5, 0, 0, 107, 39 },
        { XML_RECORD_KIND_CDATA, 5, 0, 0, 155, 6 },
        { XML_RECORD_KIND_COMMENT, 5, 0, 0, 168, 2 },
        { XML_RECORD_KIND_END, 5, 175, 5, 0, 0 },
        { XML_RECORD_KIND_END, 1, 183, 4, 0, 0 }
    };
    const NUINT length = (NUINT) (sizeof(document) - 1);
    const NUINT capacity = (NUINT) (sizeof(expected) / sizeof(expected[0]));
    XML_RECORD records[sizeof(expected) / sizeof(expected[0])];
    NUINT count = 0;
    NUINT offset = 0;
    RESULT result = xml_read(document, length, records, capacity, &count, &offset);
    if (!matches_result(&result, 0x00, 0x01) || count != capacity || offset != length) return 1;
    for (NUINT index = 0; index < count; ++index) {
        if (!matches_record(&records[index], &expected[index])) return 2;
    }

    const BYTE dtd[] = "<!DOCTYPE root><root/>";
    if (!matches_failure(dtd, (NUINT) (sizeof(dtd) - 1), capacity, 0x86, 0x04, 0)) return 3;
    const BYTE qualified_name[] = "<ns:root/>";
    if (!matches_failure(qualified_name, (NUINT) (sizeof(qualified_name) - 1), capacity, 0x86, 0x04, 3)) return 4;
    const BYTE namespace_declaration[] = "<root xmlns='urn:example'/>";
    if (!matches_failure(namespace_declaration, (NUINT) (sizeof(namespace_declaration) - 1), capacity, 0x86, 0x04, 6)) return 5;
    const BYTE unsupported_version[] = "<?xml version='1.1'?><root/>";
    if (!matches_failure(unsupported_version, (NUINT) (sizeof(unsupported_version) - 1), capacity, 0x86, 0x04, 15)) return 6;

    const BYTE mismatched[] = "<root><child></root>";
    if (!matches_failure(mismatched, (NUINT) (sizeof(mismatched) - 1), capacity, 0x83, 0x03, 15)) return 7;
    const BYTE duplicate[] = "<r a='1' a='2'/>";
    if (!matches_failure(duplicate, (NUINT) (sizeof(duplicate) - 1), capacity, 0x83, 0x03, 9)) return 8;
    const BYTE surrogate[] = "<r>&#xD800;</r>";
    if (!matches_failure(surrogate, (NUINT) (sizeof(surrogate) - 1), capacity, 0x83, 0x03, 3)) return 9;
    const BYTE truncated_attribute[] = { 0x3C, 0x72, 0x20, 0x61, 0x3D, 0x27, 0x78 };
    if (!matches_failure(truncated_attribute, (NUINT) sizeof(truncated_attribute), capacity, 0x83, 0x03, 7)) return 10;
    const BYTE truncated_utf8[] = { 0x3C, 0x72, 0x3E, 0xF0, 0x9F };
    if (!matches_failure(truncated_utf8, (NUINT) sizeof(truncated_utf8), capacity, 0x83, 0x02, 3)) return 11;
    if (!matches_failure(0, 0, 0, 0x83, 0x03, 0)) return 12;

    if (!matches_failure(document, length, (NUINT) (capacity - 1), 0x90, 0x05, 181)) return 13;
    if (!matches_failure(document, length, 0, 0x90, 0x05, 58)) return 14;
    return 0;
}
