# CFJSNLIB

**Headers:** `cfjsnlib.h`, `cfjsnlib.hpp`\
**C++ namespace:** `catalyst`\
**Library:** `cfjsn`\
**Dependencies:** Core and CATTELIB

## Usage Notes

CFJSNLIB reads one bounded UTF-8 JSON value. The default accepts the grammar of [RFC 8259](https://www.rfc-editor.org/rfc/rfc8259.html) with Unicode scalar strings: malformed UTF-8, a leading byte order mark, unescaped controls in strings, and unpaired UTF-16 surrogate escapes are rejected. Any JSON value is permitted at the root. Enable [JSONC](https://jsonc.org/) to permit line and non-nested block comments wherever whitespace is permitted. Trailing commas additionally require an explicit option. JSON5 and serialization are not implemented.

Each value produces one record, in preorder; a container appears before its contents. Children immediately follow their parent and have a depth one greater than their parent. A subtree ends at the first following record whose depth is no greater than its root's depth, or the end of the record sequence. Duplicate object names are retained in source order. Names, strings, and numbers are not decoded or normalized. Offsets and lengths are byte counts into the original input. Comments produce no records.

## Summary

- [`CFJSNLIB_OPTIONS`](#cfjsnlib_options)
- [`CFJSNLIB_RECORD_KIND`](#cfjsnlib_record_kind)
- [`CFJSNLIB_RECORD`](#cfjsnlib_record)
- [`CFJSNLIB_FRAME`](#cfjsnlib_frame)
- [`cfjsn_read`](#cfjsn_read)

## Types

### CFJSNLIB_OPTIONS

Selects JSON syntax or JSONC extensions. The C++ equivalent is `JSON_OPTIONS`.

| Constant | Value | Meaning |
| --- | --- | --- |
| `CFJSNLIB_OPTIONS_JSON` | `0x00` | JSON without comments or trailing commas. |
| `CFJSNLIB_OPTIONS_JSONC` | `0x01` | Allow comments. |
| `CFJSNLIB_OPTIONS_TRAILING_COMMAS` | `0x02` | Allow one trailing comma in a nonempty object or array; combine with `CFJSNLIB_OPTIONS_JSONC`. |

### CFJSNLIB_RECORD_KIND

Identifies the value in the input. The C++ equivalent is `JSON_RECORD_KIND`.

| Constant | Value | Meaning |
| --- | --- | --- |
| `CFJSNLIB_RECORD_KIND_OBJECT` | `0x01` | Object. |
| `CFJSNLIB_RECORD_KIND_ARRAY` | `0x02` | Array. |
| `CFJSNLIB_RECORD_KIND_STRING` | `0x03` | String. |
| `CFJSNLIB_RECORD_KIND_NUMBER` | `0x04` | Number. |
| `CFJSNLIB_RECORD_KIND_TRUE` | `0x05` | True. |
| `CFJSNLIB_RECORD_KIND_FALSE` | `0x06` | False. |
| `CFJSNLIB_RECORD_KIND_NULL` | `0x07` | Null. |

### CFJSNLIB_RECORD

Indexes a value and its optional member name. The C++ equivalent is `JSON_RECORD`.

```c
typedef struct CFJSNLIB_RECORD {
    CFJSNLIB_RECORD_KIND kind;
    CATALYST_NUINT depth;
    CATALYST_NUINT name_offset;
    CATALYST_NUINT name_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFJSNLIB_RECORD;
```

**kind:** Value kind.\
**depth:** Open containers preceding this value; zero at the root.\
**name_offset**, **name_length:** Quoted object member name, including its quotes and original escapes. Both are zero outside an object member. An empty member name has length two.\
**value_offset**, **value_length:** Entire value, including quotes or container delimiters where applicable. No adjacent whitespace or comments are included. A container span includes internal whitespace and comments.

### CFJSNLIB_FRAME

Holds private scratch state for one open object or array. The C++ equivalent is `JSON_FRAME`.

```c
typedef struct CFJSNLIB_FRAME {
    CATALYST_NUINT record_index;
    CATALYST_BYTE state;
} CFJSNLIB_FRAME;
```

**record_index:** Scratch index of the open container.\
**state:** Scratch parsing state. Do not initialize or inspect frame fields; the function writes them before reading them.

## Functions

### cfjsn_read

```c
CATALYST_RESULT cfjsn_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFJSNLIB_OPTIONS options, CFJSNLIB_RECORD* records, CATALYST_NUINT capacity, CFJSNLIB_FRAME* frames, CATALYST_NUINT frame_capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);
```

Reads a single value, without allocation or ownership transfer. The C++ equivalent is `json_read`.

**Parameters:**\
**input:** Readable UTF-8 bytes; may be null only when `length` is zero. A terminator is not required.\
**length:** Readable byte extent.\
**options:** JSON, JSONC, or JSONC combined with trailing commas.\
**records:** Writable, aligned record array; may be null only when `capacity` is zero.\
**capacity:** Number of writable records.\
**frames:** Writable, aligned scratch array; may be null only when `frame_capacity` is zero.\
**frame_capacity:** Number of writable frames. Each simultaneously open object or array requires one frame. A scalar at the root does not need frames.\
**count:** Writable record count. Set to zero on failure; do not use any records on failure.\
**error_offset:** Writable byte offset. On success, set to `length`. On failure, identifies the rejected byte, the opening byte of a value that exceeded capacity, the originating escape for an unpaired surrogate, or the input extent when more bytes were needed. Invalid options report offset zero.

The input, record and frame arrays, and output scalars must not overlap. Each span is meaningful only while the original bytes remain available and unchanged. Frames need not remain available after the call.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81010102` | Invalid argument | Options rejected. | Parameter index 2. |
| `0x83010200` | Malformed input | Invalid or unterminated comment at a value or delimiter boundary. | — |
| `0x83010300` | Malformed input | Expected a comma or closing delimiter. | — |
| `0x83010400` | Malformed input | Object member name malformed or missing. | — |
| `0x83010500` | Malformed input | Invalid or unterminated comment before a colon. | — |
| `0x83010600` | Malformed input | Expected a colon. | — |
| `0x83010700` | Malformed input | Invalid or unterminated comment after a colon. | — |
| `0x83010800` | Malformed input | Data follows the root value. | — |
| `0x00010900` | Success | Input consumed. | — |
| `0x83010A00` | Malformed input | Value malformed or missing. | — |
| `0x90010B00` | Buffer overflow | Next value exceeds record capacity. | — |
| `0x90010C00` | Buffer overflow | Next container exceeds frame capacity. | — |
