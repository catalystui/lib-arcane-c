# CFINILIB

**Headers:** `cfinilib.h`, `cfinilib.hpp`\
**C++ namespace:** `catalyst`\
**Library:** `cfini`\
**Dependencies:** Core and CATTELIB

## Usage Notes

CFINILIB reads a bounded UTF-8 INI configuration. It accepts an optional leading UTF-8 BOM, LF, CRLF, or CR line endings, blank lines, and full-line semicolon comments. A final line does not require a terminator. Records begin with a bracketed section name or contain a key and value separated at the first equals sign. Leading and trailing ASCII spaces and tabs around fields are not part of their spans. Names cannot be empty. Key case, section order, duplicates, and literal value text are retained; an empty value is distinct from `null`, which is ordinary text. No inline comments, escaping, type conversion, filesystem access, or writer is provided.

Record spans are byte offsets and lengths relative to the caller's original buffer, including its BOM when present. Records before any section belong to the global scope. A section record starts a new section, even if there are no following entries or its name already occurred. The parser does not resolve duplicates.

## Summary

- [`CFINILIB_RECORD_KIND`](#cfinilib_record_kind)
- [`CFINILIB_RECORD`](#cfinilib_record)
- [`cfini_read`](#cfini_read)

## Types

### CFINILIB_RECORD_KIND

Identifies the record as a section or an entry. The C++ equivalent is `INI_RECORD_KIND`.

| Constant | Value | Meaning |
| --- | --- | --- |
| `CFINILIB_RECORD_KIND_SECTION` | `0x01` | Section heading. |
| `CFINILIB_RECORD_KIND_ENTRY` | `0x02` | Key and value. |

### CFINILIB_RECORD

Indexes a single section or entry. The C++ equivalent is `INI_RECORD`.

```c
typedef struct CFINILIB_RECORD {
    CFINILIB_RECORD_KIND kind;
    CATALYST_NUINT name_offset;
    CATALYST_NUINT name_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFINILIB_RECORD;
```

- `kind`: Section or entry.
- `name_offset`, `name_length`: Section or key span.
- `value_offset`, `value_length`: Entry value span; both zero for a section. A zero-length entry value is valid and its offset can equal the input extent.

## Functions

### cfini_read

```c
CATALYST_RESULT cfini_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFINILIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);
```

Reads the record sequence without modifying or owning the input. The C++ equivalent is `ini_read`.

**Parameters:**
- `input`: Readable UTF-8 bytes; may be null only when `length` is zero. No terminating zero is required.
- `length`: Readable byte extent.
- `records`: Writable, aligned record storage; may be null only when `capacity` is zero.
- `capacity`: Writable record count, not byte count.
- `count`: Writable record count. Set to zero on failure; ignore all records on failure, including any earlier writes.
- `error_offset`: Writable byte offset. On success, set to `length`. On failure, points to the first reported malformed byte or to the first non-space byte of the affected record.

The readable input, writable record array, and output scalars must not overlap. The caller owns the source buffer and must retain it while using the spans. The records borrow offsets only and never acquire ownership.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Input consumed. | — |
| `0x83010200` | Malformed input | Disallowed ASCII control byte. | — |
| `0x83010300` | Malformed input | Invalid or truncated UTF-8 sequence. | — |
| `0x83010400` | Malformed input | Section has no closing bracket or has text following it. | — |
| `0x83010500` | Malformed input | Section name is empty. | — |
| `0x83010600` | Malformed input | Entry is missing its equals sign. | — |
| `0x83010700` | Malformed input | Entry key is empty. | — |
| `0x90010800` | Buffer overflow | The next record exceeds output capacity. | — |
