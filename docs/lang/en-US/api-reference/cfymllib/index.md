# CFYMLLIB

**Headers:** `cfymllib.h`, `cfymllib.hpp`\
**C++ namespace:** `catalyst`\
**Library:** `cfyml`\
**Dependencies:** Core and CATTELIB

## Usage Notes

CFYMLLIB reads a UTF-8 configuration subset of [YAML 1.2.2](https://yaml.org/spec/1.2.2/), not general YAML. A nonempty document starts in column one with a block mapping or sequence. Mapping entries use a string key and a colon followed by separation or end of line. Sequence entries use a dash followed by separation or end of line. Collections can nest under an entry without an inline value, using strictly deeper space indentation. For compact sequence mappings, the first key starts on the dash line, and subsequent keys align with it. Sibling entries share an indentation level; a dedent must return to an active level. A tab cannot set indentation. Implicit keys have at most 1024 Unicode characters before the colon. Blank and comment lines do not change nesting.

Input accepts a single optional leading UTF-8 BOM and LF, CRLF, or CR; a BOM within content is rejected. Separators are ASCII spaces and tabs. A hash starts a comment at the start of a token or after separation outside quoted text. Plain content is a string, including `null`, `true`, and numeric-looking values. A missing value or item without a nested block is an empty node, distinct from a quoted empty string. Single quotes support doubled apostrophes; double quotes support the escapes `\\`, `\"`, `\/`, `\n`, `\r`, and `\t`. Quoted spans exclude their delimiters and retain their escape text; no decoded storage is returned. Mapping keys compare decoded UTF-8 bytes within the same mapping, with no Unicode folding or normalization. Duplicate keys are malformed, including equivalent plain and quoted spellings. Each key is compared with earlier siblings; very wide mappings can require quadratic comparisons.

Flow collections, anchors, aliases, tags, block scalars, explicit keys, compact nested sequences, document markers and directives are unsupported. Scalar continuation lines, an unindented sequence value, and standalone root scalars are outside this profile and fail layout or syntax checks. Nested mappings and sequences represented as their own indented blocks are supported. The reader does not resolve types, perform I/O, allocate, or write YAML.

## Summary

- [`CFYMLLIB_KIND`](#cfymllib_kind), [`CFYMLLIB_STYLE`](#cfymllib_style)
- [`CFYMLLIB_SPAN`](#cfymllib_span), [`CFYMLLIB_RECORD`](#cfymllib_record), [`CFYMLLIB_FRAME`](#cfymllib_frame)
- [`cfyml_read`](#cfyml_read)

## Types

### CFYMLLIB_KIND

A byte discriminator for an empty node (`CFYMLLIB_KIND_EMPTY`), string (`CFYMLLIB_KIND_STRING`), mapping (`CFYMLLIB_KIND_MAPPING`), or sequence (`CFYMLLIB_KIND_SEQUENCE`). The C++ equivalent is `YAML_KIND`.

### CFYMLLIB_STYLE

A byte discriminator for absent (`CFYMLLIB_STYLE_ABSENT`), plain (`CFYMLLIB_STYLE_PLAIN`), single-quoted (`CFYMLLIB_STYLE_SINGLE`), or double-quoted (`CFYMLLIB_STYLE_DOUBLE`) source text. The C++ equivalent is `YAML_STYLE`.

### CFYMLLIB_SPAN

Indexes text in the original input at byte `offset` for `length` bytes, with a `style` describing interpretation. A span with absent style has zero offset and length and must not be treated as an empty quoted string. The C++ equivalent is `YAML_SPAN`.

```c
typedef struct CFYMLLIB_SPAN {
    CATALYST_NUINT offset;
    CATALYST_NUINT length;
    CFYMLLIB_STYLE style;
} CFYMLLIB_SPAN;
```

### CFYMLLIB_RECORD

Indexes a node and its ordered children. The first record, when present, represents the document root. Following `first_child` and `next_sibling` traverses each collection's entries in source order. An absent index is `CFYMLLIB_NO_RECORD`. Only mapping entries have a key span; only string nodes have a value span. The C++ equivalent is `YAML_RECORD`.

```c
typedef struct CFYMLLIB_RECORD {
    CFYMLLIB_KIND kind;
    CFYMLLIB_SPAN key;
    CFYMLLIB_SPAN value;
    CATALYST_NUINT first_child;
    CATALYST_NUINT next_sibling;
} CFYMLLIB_RECORD;
```

### CFYMLLIB_FRAME

Supplies writable parser scratch for one active block level, including the root. No frame contents are returned for caller use. The C++ equivalent is `YAML_FRAME`.

```c
typedef struct CFYMLLIB_FRAME {
    CATALYST_NUINT record;
    CATALYST_NUINT indent;
    CATALYST_NUINT last_child;
} CFYMLLIB_FRAME;
```

## Functions

### cfyml_read

```c
CATALYST_RESULT cfyml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFYMLLIB_RECORD* records, CATALYST_NUINT capacity, CFYMLLIB_FRAME* scratch, CATALYST_NUINT depth_capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);
```

Reads a block document into bounded caller storage. The input is borrowed, not copied, and must remain available for span use. The C++ equivalent is `yaml_read`.

**Parameters:**
- `input`: Readable UTF-8 bytes; may be null only when `length` is zero. No zero terminator is required.
- `length`: Source extent, in bytes.
- `records`: Writable, aligned records; may be null only when `capacity` is zero.
- `capacity`: Number of writable records.
- `scratch`: Writable, aligned frames; may be null only when `depth_capacity` is zero.
- `depth_capacity`: Number of writable frames. The root counts as one level.
- `count`: Writable count of produced records, including a root when the source contains a document. This is zero on failure; ignore every record on failure.
- `error_offset`: Writable byte offset from the original input, including a BOM. This is the extent on success and identifies the affected source position on failure.

Input, records, scratch, and output scalars must not overlap.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Input consumed. | — |
| `0x83010200` | Malformed input | Invalid UTF-8, disallowed raw control, or interior BOM. | — |
| `0x83010300` | Malformed input | Invalid or out-of-profile token syntax. | — |
| `0x83010400` | Malformed input | Tab at indentation boundary. | — |
| `0x83010500` | Malformed input | Invalid or out-of-profile block layout. | — |
| `0x83010600` | Malformed input | Duplicate mapping key. | — |
| `0x85010700` | Not implemented | Unsupported YAML feature or escape. | — |
| `0x90010800` | Buffer overflow | Insufficient record capacity. | — |
| `0x90010900` | Buffer overflow | Insufficient block depth capacity. | — |
