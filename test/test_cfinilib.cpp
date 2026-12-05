#include "cfinilib.hpp"

using namespace catalyst;

static BOOL matches_result(RESULT result, BYTE status, BYTE operation) {
    return result.status == status && result.context == (BYTE) 0x01 && result.operation == operation && result.detail == (BYTE) 0;
}

static BOOL matches_record(const INI_RECORD* record, INI_RECORD_KIND kind, NUINT name_offset, NUINT name_length, NUINT value_offset, NUINT value_length) {
    return record->kind == kind && record->name_offset == name_offset && record->name_length == name_length && record->value_offset == value_offset && record->value_length == value_length;
}

static BOOL matches_failure(const BYTE* input, NUINT length, BYTE operation, NUINT offset) {
    INI_RECORD records[2];
    NUINT count = 2;
    NUINT errorOffset = length;
    RESULT result = cfini_read(input, length, records, 2, &count, &errorOffset);
    return matches_result(result, STATUS_CODE_ERROR_MALFORMED_INPUT, operation) && count == (NUINT) 0 && errorOffset == offset;
}

int main() {
    // UTF-8 BOM, whitespace, comments, mixed line endings, duplicate records, and an unterminated final line.
    const BYTE input[] = "\xef\xbb\xbf\t; ignored\r\n \t\n\tMode \t= a=b;z \r[ One\t ]\r\nMode=\t \nMode=null\rmode=\xc3\xa9\n[One]";
    const NUINT length = (NUINT) (sizeof(input) - 1);
    INI_RECORD records[7];
    NUINT count = 0;
    NUINT errorOffset = 0;
    RESULT result = ini_read(input, length, records, 6, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_SUCCESS, 0x01) || count != (NUINT) 6 || errorOffset != length) return 1;
    if (!matches_record(&records[0], INI_RECORD_KIND_ENTRY, 19, 4, 27, 5)) return 2;
    if (!matches_record(&records[1], INI_RECORD_KIND_SECTION, 36, 3, 0, 0)) return 3;
    if (!matches_record(&records[2], INI_RECORD_KIND_ENTRY, 44, 4, 49, 0)) return 4;
    if (!matches_record(&records[3], INI_RECORD_KIND_ENTRY, 52, 4, 57, 4)) return 5;
    if (!matches_record(&records[4], INI_RECORD_KIND_ENTRY, 62, 4, 67, 2)) return 6;
    if (!matches_record(&records[5], INI_RECORD_KIND_SECTION, 71, 3, 0, 0)) return 7;

    records[5].kind = 0;
    records[5].name_offset = 0;
    records[5].name_length = 0;
    records[5].value_offset = 0;
    records[5].value_length = 0;
    result = cfini_read(input, length, records, 5, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08) || count != (NUINT) 0 || errorOffset != (NUINT) 70) return 8;
    if (!matches_record(&records[5], 0, 0, 0, 0, 0)) return 9;

    count = 6;
    errorOffset = length;
    result = cfini_read(0, 0, 0, 0, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_SUCCESS, 0x01) || count != (NUINT) 0 || errorOffset != (NUINT) 0) return 10;
    const BYTE noRecords[] = "\xef\xbb\xbf \t; comment\r\n\t";
    const NUINT noRecordsLength = (NUINT) (sizeof(noRecords) - 1);
    result = ini_read(noRecords, noRecordsLength, 0, 0, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_SUCCESS, 0x01) || count != (NUINT) 0 || errorOffset != noRecordsLength) return 11;

    const BYTE bounded[] = { 0x20, 0x6b, 0x3d, 0x7f };
    result = cfini_read(bounded, 3, records, 1, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_SUCCESS, 0x01) || count != (NUINT) 1 || errorOffset != (NUINT) 3) return 12;
    if (!matches_record(&records[0], INI_RECORD_KIND_ENTRY, 1, 1, 3, 0)) return 13;
    result = ini_read(bounded, 3, 0, 0, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08) || count != (NUINT) 0 || errorOffset != (NUINT) 1) return 14;
    if (!matches_failure(bounded, 4, 0x02, 3)) return 15;

    const BYTE truncated[] = { 0x6b, 0x3d, 0xf0, 0x9f, 0x98, 0x80 };
    result = ini_read(truncated, 6, records, 1, &count, &errorOffset);
    if (!matches_result(result, STATUS_CODE_SUCCESS, 0x01) || count != (NUINT) 1 || errorOffset != (NUINT) 6) return 16;
    if (!matches_record(&records[0], INI_RECORD_KIND_ENTRY, 0, 1, 2, 4)) return 17;
    if (!matches_failure(truncated, 5, 0x03, 2)) return 18;
    const BYTE invalid[] = { 0x6b, 0x3d, 0xc0, 0xaf };
    if (!matches_failure(invalid, (NUINT) sizeof(invalid), 0x03, 2)) return 19;

    const BYTE openSection[] = "k=v\r\n [section";
    if (!matches_failure(openSection, (NUINT) (sizeof(openSection) - 1), 0x04, 6)) return 20;
    const BYTE afterSection[] = "[section]suffix";
    if (!matches_failure(afterSection, (NUINT) (sizeof(afterSection) - 1), 0x04, 0)) return 21;
    const BYTE emptySection[] = " \t[ \t]";
    if (!matches_failure(emptySection, (NUINT) (sizeof(emptySection) - 1), 0x05, 2)) return 22;
    const BYTE missingEquals[] = "k=v\n  key ";
    if (!matches_failure(missingEquals, (NUINT) (sizeof(missingEquals) - 1), 0x06, 6)) return 23;
    const BYTE emptyKey[] = "k=v\r\t =value";
    if (!matches_failure(emptyKey, (NUINT) (sizeof(emptyKey) - 1), 0x07, 6)) return 24;
    return 0;
}
