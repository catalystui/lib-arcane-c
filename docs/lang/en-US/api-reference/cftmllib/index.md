# CFTMLLIB

**Headers:** `cftmllib.h`, `cftmllib.hpp`\
**C++ namespace:** `catalyst`\
**Library:** `cftml`\
**Dependencies:** Core and CATTELIB

## Usage Notes

The reader accepts a configuration profile of [TOML 1.0.0](https://toml.io/en/v1.0.0), not every TOML document:

- UTF-8 without a BOM, LF or CRLF line endings, spaces, tabs, and comments.
- Ordinary table headers and assignments. Paths may contain bare, basic quoted, or literal quoted key segments; escapes in basic quoted keys are outside this profile.
- Single-line basic and literal strings, booleans, integer and float syntax, including base prefixes and special floating-point lexemes. Values remain in their original source form; the reader does not convert numbers or unescape strings.
- Arrays, including mixed element types, trailing commas, comments, and nesting up to 16 arrays. The reader validates an array as one complete value and records a span for the array, not individual elements.

Dates, times, multiline strings, inline tables, arrays of tables, and syntax outside the profile fail rather than being interpreted as another type. Quoted and bare path components with identical content are equivalent, case is significant, and duplicate definitions or conflicting table and value paths are rejected. The existing record array is used to check previously defined paths without allocation; this can require quadratic comparisons in the number of records.

All offsets and lengths are in bytes, relative to the source passed to the reader. Each accepted statement produces one record. Records preserve source order. A table declaration provides its full table path. An assignment provides the current table path and a relative key path; a zero table length means global scope. Dotted components are not collapsed into strings.

## Summary

- [`CFTMLLIB_RECORD_KIND`](#cftmllib_record_kind)
- [`CFTMLLIB_RECORD`](#cftmllib_record)
- [`cftml_read`](#cftml_read)

## Types

### CFTMLLIB_RECORD_KIND

Identifies a table declaration or a value category. The C++ equivalent is `TOML_RECORD_KIND`.

| Constant | Value |
| --- | --- |
| `CFTMLLIB_RECORD_KIND_TABLE` | `0x01` |
| `CFTMLLIB_RECORD_KIND_STRING` | `0x02` |
| `CFTMLLIB_RECORD_KIND_BOOLEAN` | `0x03` |
| `CFTMLLIB_RECORD_KIND_INTEGER` | `0x04` |
| `CFTMLLIB_RECORD_KIND_FLOAT` | `0x05` |
| `CFTMLLIB_RECORD_KIND_ARRAY` | `0x06` |

### CFTMLLIB_RECORD

Indexes one statement and its original byte spans. The C++ equivalent is `TOML_RECORD`.

```c
typedef struct CFTMLLIB_RECORD {
    CFTMLLIB_RECORD_KIND kind;
    CATALYST_NUINT table_offset;
    CATALYST_NUINT table_length;
    CATALYST_NUINT key_offset;
    CATALYST_NUINT key_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFTMLLIB_RECORD;
```

- `kind`: Declaration or value category.
- `table_offset`, `table_length`: Table path without its enclosing brackets. Both zero for a global assignment.
- `key_offset`, `key_length`: Relative key path, including quotes where present. Both zero for a table declaration.
- `value_offset`, `value_length`: Complete assignment value, including delimiters where present. Both zero for a table declaration.

## Functions

### cftml_read

```c
CATALYST_RESULT cftml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFTMLLIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);
```

Validates the supported configuration profile and records source spans without writing to or owning the input. The C++ equivalent is `toml_read`.

**Parameters:**
- `input`: Readable UTF-8 bytes. May be null only when `length` is zero.
- `length`: Readable byte extent. No terminator is required.
- `records`: Writable, aligned record storage. May be null only when `capacity` is zero.
- `capacity`: Writable extent in records.
- `count`: Written record count on success, zero on failure. Discard all records if the call fails.
- `error_offset`: Diagnostic byte offset or `length` on success. Encoding validation precedes parsing; syntax offsets identify where parsing stopped, and conflicts and capacity failures identify the start of the statement.

The readable buffer, record storage, and output scalars must not overlap. Caller-owned input must remain available and unchanged while its byte spans are in use.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Input consumed. | — |
| `0x83010200` | Malformed input | Invalid UTF-8, control character, or lone carriage return. | — |
| `0x83010300` | Malformed input | Invalid or unsupported table header. | — |
| `0x83010400` | Malformed input | Invalid or unsupported assignment key or separator. | — |
| `0x83010500` | Malformed input | Invalid or unsupported value, including excessive array nesting. | — |
| `0x83010600` | Malformed input | Unexpected bytes after the statement. | — |
| `0x83010700` | Malformed input | Duplicate or conflicting key path. | — |
| `0x90010800` | Buffer overflow | No space for the next record. | — |
