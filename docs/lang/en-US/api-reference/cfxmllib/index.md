# CFXMLLIB

**Headers:** `cfxmllib.h`, `cfxmllib.hpp`\
**C++ namespace:** `catalyst`\
**Library:** `cfxml`\
**Dependencies:** Core and CATTELIB

## Usage Notes

CFXMLLIB reads a [W3C XML 1.0](https://www.w3.org/TR/xml/) subset from one bounded UTF-8 byte buffer. It accepts one root; nested elements; empty-element tags; quoted attributes; ordered mixed content; comments; CDATA; the five predefined entities; and decimal or hexadecimal XML character references. It validates raw UTF-8 and XML character ranges. An optional leading UTF-8 BOM and XML declaration are accepted. The declaration must specify version 1.0 and, if present, an encoding of UTF-8; it can specify standalone yes or no.

Names use the ASCII subset of XML Name with colon excluded. Names are case-sensitive and attribute names cannot repeat in the same tag. Namespace declarations and qualified names, non-ASCII names, processing instructions, DTDs and all non-predefined named entities are outside this profile. No network or filesystem operations, entity expansion, XML validation against a schema, or writer is provided.

Input is not copied. Spans preserve source bytes, without entity expansion, line-ending or attribute normalization, or unescaping. Element names exclude tag delimiters, attribute values exclude quotes, and comment and CDATA values exclude their delimiters. Whitespace outside the root is not represented. BOMs and declarations also do not generate records. Offsets include any BOM. Records are in source order: attributes immediately follow the corresponding start or empty-element record. Nesting is bounded by record capacity; there is no recursive call stack per element.

## Summary

- [`CFXMLLIB_NO_PARENT`](#cfxmllib_no_parent)
- [`CFXMLLIB_RECORD_KIND`](#cfxmllib_record_kind)
- [`CFXMLLIB_RECORD`](#cfxmllib_record)
- [`cfxml_read`](#cfxml_read)

## Constants

### CFXMLLIB_NO_PARENT

The sentinel set for the root element and top-level comments. Defined as `CATALYST_NUINT_MAX`; it cannot represent a valid record index.

## Types

### CFXMLLIB_RECORD_KIND

Identifies the grammar role of each record. The C++ equivalent is `XML_RECORD_KIND`.

| Constant | Value | Meaning |
| --- | --- | --- |
| `CFXMLLIB_RECORD_KIND_START` | `0x01` | Opening tag of a nonempty-form element. |
| `CFXMLLIB_RECORD_KIND_END` | `0x02` | Closing tag of an element. |
| `CFXMLLIB_RECORD_KIND_EMPTY` | `0x03` | Empty-element tag with no separate end record. |
| `CFXMLLIB_RECORD_KIND_ATTRIBUTE` | `0x04` | Named attribute with a quoted value. |
| `CFXMLLIB_RECORD_KIND_TEXT` | `0x05` | Character data, with original references intact. |
| `CFXMLLIB_RECORD_KIND_CDATA` | `0x06` | Literal data in a CDATA section. |
| `CFXMLLIB_RECORD_KIND_COMMENT` | `0x07` | Comment text. |

### CFXMLLIB_RECORD

Indexes one syntactic record in the original input. The C++ equivalent is `XML_RECORD`.

```c
typedef struct CFXMLLIB_RECORD {
    CFXMLLIB_RECORD_KIND kind;
    CATALYST_NUINT parent;
    CATALYST_NUINT name_offset;
    CATALYST_NUINT name_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFXMLLIB_RECORD;
```

- `kind`: One of the XML record kinds above.
- `parent`: Zero-based index of the enclosing start record, or `CFXMLLIB_NO_PARENT` when there is no enclosing element. For attributes, it is the owning start or empty-element record; for an end record, it is the matching start record.
- `name_offset`, `name_length`: Name span in bytes; both are zero when not applicable.
- `value_offset`, `value_length`: Raw value span in bytes; both are zero when not applicable. An applicable value may be empty.

## Functions

### cfxml_read

Reads a bounded UTF-8 XML document into caller-owned records. The C++ equivalent is `xml_read`.

```c
CATALYST_RESULT cfxml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFXMLLIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);
```

**Parameters:**

- `input`: Original readable UTF-8 bytes. May be null only when `length` is zero. A null terminator is not required.
- `length`: Readable byte extent.
- `records`: Writable, aligned record storage. May be null only when `capacity` is zero.
- `capacity`: Writable record count, not byte count.
- `count`: Writable result count. Set to zero on failure; no records are usable on failure, including earlier writes.
- `error_offset`: Writable input byte offset. Set to `length` on success or the diagnosed byte on failure. Truncation can report `length`. Character encoding is checked before the grammar.

The input, record array, and output scalars must not overlap. The caller owns the input and must keep it valid while resolving returned spans.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Document consumed. | — |
| `0x83010200` | Malformed input | Invalid UTF-8 or forbidden XML character. | — |
| `0x83010300` | Malformed input | Invalid XML syntax or character reference. | — |
| `0x86010400` | System not supported | Construct is outside this reader's profile. | — |
| `0x90010500` | Buffer overflow | The next record exceeds output capacity. | — |
