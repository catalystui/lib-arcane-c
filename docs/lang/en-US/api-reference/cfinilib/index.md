# CFINILIB

**Headers:** `cfinilib.h`, `cfinilib.hpp`\
**C++ namespace:** `catalyst`\
**Library:** `cfini`\
**Dependencies:** Core and CATTELIB

## Usage Notes

CFINILIB reads a bounded UTF-8 INI configuration. It accepts an optional leading UTF-8 BOM, LF, CRLF, or CR line endings, blank lines, and full-line semicolon comments. A final line does not require a terminator. Records begin with a bracketed section name or contain a key and value separated at the first equals sign. Leading and trailing ASCII spaces and tabs around fields are not part of their spans. Names cannot be empty. Key case, section order, duplicates, and literal value text are retained; an empty value is distinct from `null`, which is ordinary text. No inline comments, escaping, type conversion, filesystem access, or writer is provided.

Record spans are byte offsets and lengths relative to the caller's original buffer, including its BOM when present. Records before any section belong to the global scope. A section record starts a new section, even if there are no following entries or its name already occurred. The parser does not resolve duplicates.

The optional document layer does not change record parsing. It stores only spans borrowed from immutable UTF-8 input or edits; retain their bytes until all documents, snapshots and returned views that refer to them stop using them. A null value is explicit; imported literal `null` stays text. For section lookup only, ASCII `A`–`Z` fold by default, with other bytes exact. Supply an equality callback to use the application's Unicode comparison rules. Keys always match exact bytes. The root has numeric identifier zero, and no name. A removed section identifier expires and its slot can be reused. Callers synchronize access and supply valid aligned, nonoverlapping object, byte, array, and output storage. Name and key spans are nonempty valid UTF-8; each value text span is valid UTF-8. A section identifier passed to a value operation must refer to the root or a currently live named section. Arcane allocates no memory and owns no buffers.

Legacy debug INI is an independent opt-in import; neither the strict reader nor its document import changes. It accepts valid UTF-8 with an optional UTF-8 BOM, borrows the original bytes, and uses the old debug configuration's line and lookup rules. The caller supplies the bytes; this library does not open files, inspect the environment, cache lookups, or decode other encodings.

## Summary

- [`CFINILIB_RECORD_KIND`](#cfinilib_record_kind)
- [`CFINILIB_RECORD`](#cfinilib_record)
- [`cfini_read`](#cfini_read)
- [`CFINILIB_SPAN`](#cfinilib_span)
- [`CFINILIB_VALUE`](#cfinilib_value)
- [`CFINILIB_SECTION`](#cfinilib_section)
- [`CFINILIB_ENTRY`](#cfinilib_entry)
- [`CFINILIB_SECTION_EQUAL`](#cfinilib_section_equal)
- [`CFINILIB_DOCUMENT`](#cfinilib_document)
- [`cfini_document_init`](#cfini_document_init)
- [`cfini_document_find_section`](#cfini_document_find_section)
- [`cfini_document_add_section`](#cfini_document_add_section)
- [`cfini_document_remove_section`](#cfini_document_remove_section)
- [`cfini_document_find_value`](#cfini_document_find_value)
- [`cfini_document_set_value`](#cfini_document_set_value)
- [`cfini_document_remove_value`](#cfini_document_remove_value)
- [`cfini_document_import`](#cfini_document_import)
- [`cfini_document_copy`](#cfini_document_copy)
- [`cfini_document_import_legacy_debug`](#cfini_document_import_legacy_debug)
- [`cfini_document_find_legacy_debug_value`](#cfini_document_find_legacy_debug_value)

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

### CFINILIB_SPAN

`data` and `length` identify immutable UTF-8 bytes without a terminator. A zero-length text span may have a null pointer. Section names and keys must have positive length. The C++ equivalent is `INI_SPAN`.

```c
typedef struct CFINILIB_SPAN {
    const CATALYST_BYTE* data;
    CATALYST_NUINT length;
} CFINILIB_SPAN;
```

### CFINILIB_VALUE

`is_null` distinguishes a present null value from text. For null output, `text` is `{ 0, 0 }`; a present empty string has zero length and `is_null` false. The C++ equivalent is `INI_VALUE`.

```c
typedef struct CFINILIB_VALUE {
    CFINILIB_SPAN text;
    CATALYST_BOOL is_null;
} CFINILIB_VALUE;
```

### CFINILIB_SECTION

`name` is the original spelling; zero length denotes an unused slot. Live named section identifiers are one plus the array index. The C++ equivalent is `INI_SECTION`.

```c
typedef struct CFINILIB_SECTION {
    CFINILIB_SPAN name;
} CFINILIB_SECTION;
```

### CFINILIB_ENTRY

`section` is zero for the root or a live named section identifier. `key` is the exact spelling. `value` is the current value. The C++ equivalent is `INI_ENTRY`.

```c
typedef struct CFINILIB_ENTRY {
    CATALYST_NUINT section;
    CFINILIB_SPAN key;
    CFINILIB_VALUE value;
} CFINILIB_ENTRY;
```

### CFINILIB_SECTION_EQUAL

Optional equality callback for section names. `context` is the supplied borrowed context; `left` and `right` are normal nonempty section names. Return true for equivalent names. Equality must be stable, reflexive, symmetric, and transitive. Do not mutate or reenter the document from this callback. The C++ equivalent is `INI_SECTION_EQUAL`.

```c
typedef CATALYST_BOOL (*CFINILIB_SECTION_EQUAL)(void* context, CFINILIB_SPAN left, CFINILIB_SPAN right);
```

### CFINILIB_DOCUMENT

`sections` and `entries` are caller-owned arrays; `section_capacity` and `entry_capacity` are their element counts. `entry_count` counts a dense input/insert-ordered prefix. `section_equal` and `context` are caller-provided comparison state. Observe the fields through a const document; mutate them only through these functions. The C++ equivalent is `INI_DOCUMENT`.

```c
typedef struct CFINILIB_DOCUMENT {
    CFINILIB_SECTION* sections;
    CATALYST_NUINT section_capacity;
    CFINILIB_ENTRY* entries;
    CATALYST_NUINT entry_capacity;
    CATALYST_NUINT entry_count;
    CFINILIB_SECTION_EQUAL section_equal;
    void* context;
} CFINILIB_DOCUMENT;
```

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

### cfini_document_init

```c
void cfini_document_init(CFINILIB_DOCUMENT* document, CFINILIB_SECTION* sections, CATALYST_NUINT section_capacity, CFINILIB_ENTRY* entries, CATALYST_NUINT entry_capacity, CFINILIB_SECTION_EQUAL section_equal, void* context);
```

Initializes an empty document. No bytes in its backing arrays are owned by Arcane. The C++ equivalent is `ini_document_init`.

**Parameters:**
- `document`: Writable document.
- `sections`: Writable, aligned section slots. Null only at zero section capacity.
- `section_capacity`: Number of writable section slots.
- `entries`: Writable, aligned entry slots. Null only at zero entry capacity.
- `entry_capacity`: Number of writable entry slots.
- `section_equal`: Optional section name comparator; null selects ASCII folding with all other bytes exact.
- `context`: Borrowed comparator state, passed unchanged (may be null).

### cfini_document_find_section

```c
CATALYST_BOOL cfini_document_find_section(const CFINILIB_DOCUMENT* document, CFINILIB_SPAN name, CATALYST_NUINT* section);
```

Resolves a name without modifying the document. The C++ equivalent is `ini_document_find_section`.

**Parameters:**
- `document`: Initialized document.
- `name`: Nonempty section name.
- `section`: Writable numeric section identifier.

**Returns:** True on a match; false leaves `section` unchanged.

### cfini_document_add_section

```c
CATALYST_RESULT cfini_document_add_section(CFINILIB_DOCUMENT* document, CFINILIB_SPAN name, CATALYST_NUINT* section);
```

Resolves an existing section or stores the new name in the first free slot. Does not replace or clear existing entries. The C++ equivalent is `ini_document_add_section`.

**Parameters:**
- `document`: Writable initialized document.
- `name`: Nonempty section name; retain it if inserted.
- `section`: Writable identifier. Unchanged on failure.

**Context:** `0x02`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01020100` | Success, no-op | An equivalent section already exists. | — |
| `0x00020200` | Success | New section stored. | — |
| `0x90020300` | Buffer overflow | No free section slots. | — |

### cfini_document_remove_section

```c
CATALYST_BOOL cfini_document_remove_section(CFINILIB_DOCUMENT* document, CFINILIB_SPAN name);
```

Removes a section and its entries, preserving the order of other entries. The C++ equivalent is `ini_document_remove_section`.

**Parameters:**
- `document`: Writable initialized document.
- `name`: Nonempty section name.

**Returns:** True when a section was removed. False leaves the document unchanged.

### cfini_document_find_value

```c
CATALYST_BOOL cfini_document_find_value(const CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE* value);
```

Looks up an exact key. The C++ equivalent is `ini_document_find_value`.

**Parameters:**
- `document`: Initialized document.
- `section`: Zero for root, otherwise a live section identifier.
- `key`: Nonempty key.
- `value`: Writable value.

**Returns:** True when present, including a stored null or empty text. False leaves `value` unchanged.

### cfini_document_set_value

```c
CATALYST_RESULT cfini_document_set_value(CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE value);
```

Appends an absent key or replaces only the value of an existing key. The C++ equivalent is `ini_document_set_value`.

**Parameters:**
- `document`: Writable initialized document.
- `section`: Zero for root, otherwise a live section identifier.
- `key`: Nonempty key. Retain it if it is newly inserted.
- `value`: Present text or explicit null. Retain borrowed text while referenced.

**Context:** `0x03`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00030100` | Success | Replaced the existing value. | — |
| `0x90030200` | Buffer overflow | No entry slot for a new key; document unchanged. | — |
| `0x00030300` | Success | Inserted the key. | — |

### cfini_document_remove_value

```c
CATALYST_BOOL cfini_document_remove_value(CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE* value);
```

Removes an exact key and preserves the order of remaining entries. The C++ equivalent is `ini_document_remove_value`.

**Parameters:**
- `document`: Writable initialized document.
- `section`: Zero for root, otherwise a live section identifier.
- `key`: Nonempty key.
- `value`: Writable former value.

**Returns:** True when removed; false leaves `value` and the document unchanged.

### cfini_document_import

```c
CATALYST_RESULT cfini_document_import(CFINILIB_DOCUMENT* document, const CATALYST_BYTE* input, const CFINILIB_RECORD* records, CATALYST_NUINT count, CATALYST_NUINT* record_offset);
```

Loads successful `cfini_read` records without reparsing. Repeated equivalent section headings resolve the same section; within it the last value for an exact key wins. A failed import restores the initial empty document. The C++ equivalent is `ini_document_import`.

**Parameters:**
- `document`: Writable, initialized empty document.
- `input`: The original immutable UTF-8 bytes behind the records.
- `records`: Valid initialized records from the successful read of this input.
- `count`: Number of records; input and records may be null if zero.
- `record_offset`: Writable zero-based record index, not a byte offset. On success set to count.

**Context:** `0x04`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00040100` | Success | All records imported. | — |
| `0x90040200` | Buffer overflow | A section did not fit. | — |
| `0x90040300` | Buffer overflow | An entry did not fit. | — |

### cfini_document_copy

```c
CATALYST_RESULT cfini_document_copy(const CFINILIB_DOCUMENT* source, CFINILIB_DOCUMENT* destination);
```

Copies the document's structure to independent storage, preserving active section identifiers, entry order, comparator and context. Borrowed byte spans remain shared and immutable. Use a const copy as a stable semantic snapshot or copy it to another mutable document. The C++ equivalent is `ini_document_copy`.

**Parameters:**
- `source`: Initialized document.
- `destination`: Writable initialized destination with separate storage, or source itself for a no-op. An insufficient destination is unchanged.

**Context:** `0x05`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01050100` | Success, no-op | Source and destination are the same. | — |
| `0x90050200` | Buffer overflow | Destination entry capacity is insufficient. | — |
| `0x90050300` | Buffer overflow | Destination cannot represent a live section identifier. | — |
| `0x00050400` | Success | Structure copied. | — |

### cfini_document_import_legacy_debug

```c
CATALYST_RESULT cfini_document_import_legacy_debug(CFINILIB_DOCUMENT* document, const CATALYST_BYTE* input, CATALYST_NUINT length, CATALYST_NUINT* error_offset);
```

Trims .NET whitespace around lines, section names, keys and values. It skips blank lines, full-line semicolon comments and non-heading lines without an equals sign. A trimmed line starting with `[` and ending with `]` changes the current section; an empty bracketed name returns to the root. A named section is stored only when it has an entry. The first equals sign splits an entry; an empty key is permitted. Section and key names match exact bytes; later duplicates win. Empty values become explicit null. The first ASCII-case-insensitive `null` sequence also becomes null when no preceding or following UTF-16 unit is a letter (`Lu`, `Ll`, `Lt`, `Lm`, `Lo`) or decimal digit (`Nd`). The private category table uses [UnicodeData 15.0.0](https://www.unicode.org/Public/15.0.0/ucd/UnicodeData.txt) ([Unicode data terms](https://www.unicode.org/license.txt)); supplementary scalars do not count as letters or digits here because the legacy predicate examines individual UTF-16 units. Other text remains unchanged. The C++ equivalent is `ini_document_import_legacy_debug`.

**Parameters:**  
`document`: Writable initialized empty document; success installs exact section comparison, replacing any supplied callback and context. On failure the document remains empty with its original callback and context.  
`input`: Borrowed immutable UTF-8 bytes, retained until no document, snapshot or lookup refers to them. Invalid UTF-8 is reported without substitution.  
`length`: Accessible bytes; input may be null when zero.  
`error_offset`: Writable zero-based byte offset including any BOM; on success set to length.

**Context:** `0x06`  
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00060100` | Success | All legacy entries imported. | — |
| `0x83060200` | Malformed input | UTF-8 validation failed at the reported byte. | — |
| `0x90060300` | Buffer overflow | The entry's section did not fit; offset points at that entry. | — |
| `0x90060400` | Buffer overflow | The entry did not fit; offset points at that entry. | — |

### cfini_document_find_legacy_debug_value

```c
CATALYST_BOOL cfini_document_find_legacy_debug_value(const CFINILIB_DOCUMENT* document, CFINILIB_SPAN section, CFINILIB_SPAN key, CFINILIB_VALUE* value);
```

Checks the root first and uses the named section only when the key is absent from the root. An explicit null in the root shadows a sectional value. The C++ equivalent is `ini_document_find_legacy_debug_value`.

**Parameters:**  
`document`: A document successfully imported with `cfini_document_import_legacy_debug`, or its copy.  
`section`: Exact borrowed section name, or an empty span for root-only lookup.  
`key`: Exact borrowed key; an empty key is permitted.  
`value`: Writable value receiving a borrowed text span or explicit null.

**Returns:** True for a present key, including explicit null. False leaves the output unchanged.
