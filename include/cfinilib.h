#ifndef CFINILIB_H
#define CFINILIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CFINILIB_EXPORTS)
        #define CFINILIB_API __declspec(dllexport)
    #elif defined(CFINILIB_USE_DLL)
        #define CFINILIB_API __declspec(dllimport)
    #else
        #define CFINILIB_API
    #endif
#else
    #define CFINILIB_API
#endif

/** Identifies an INI section or entry record. */
typedef CATALYST_BYTE CFINILIB_RECORD_KIND;
enum {
    CFINILIB_RECORD_KIND_SECTION = 0x01,
    CFINILIB_RECORD_KIND_ENTRY   = 0x02
};

/** Indexes an ordered section or entry in the input byte range. */
typedef struct CFINILIB_RECORD {
    CFINILIB_RECORD_KIND kind;
    CATALYST_NUINT name_offset;
    CATALYST_NUINT name_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFINILIB_RECORD;

/** Parse bounded UTF-8 INI input into caller-owned records in source order. */
CFINILIB_API CATALYST_RESULT cfini_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFINILIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);

/** Borrows a bounded span of immutable INI text. */
typedef struct CFINILIB_SPAN {
    const CATALYST_BYTE* data;
    CATALYST_NUINT length;
} CFINILIB_SPAN;

/** Distinguishes a present textual value from an explicit null value. */
typedef struct CFINILIB_VALUE {
    CFINILIB_SPAN text;
    CATALYST_BOOL is_null;
} CFINILIB_VALUE;

/** Holds one named section slot, or an unused slot when the span is empty. */
typedef struct CFINILIB_SECTION {
    CFINILIB_SPAN name;
} CFINILIB_SECTION;

/** Holds one key and value in a numeric section, where zero is the root. */
typedef struct CFINILIB_ENTRY {
    CATALYST_NUINT section;
    CFINILIB_SPAN key;
    CFINILIB_VALUE value;
} CFINILIB_ENTRY;

/** Compares two borrowed section names under a caller-defined equivalence relation. */
typedef CATALYST_BOOL (*CFINILIB_SECTION_EQUAL)(void* context, CFINILIB_SPAN left, CFINILIB_SPAN right);

/** Holds a mutable INI document in caller-owned section and entry arrays. */
typedef struct CFINILIB_DOCUMENT {
    CFINILIB_SECTION* sections;
    CATALYST_NUINT section_capacity;
    CFINILIB_ENTRY* entries;
    CATALYST_NUINT entry_capacity;
    CATALYST_NUINT entry_count;
    CFINILIB_SECTION_EQUAL section_equal;
    void* context;
} CFINILIB_DOCUMENT;

/** Initializes an empty INI document with caller-owned storage. */
CFINILIB_API void cfini_document_init(CFINILIB_DOCUMENT* document, CFINILIB_SECTION* sections, CATALYST_NUINT section_capacity, CFINILIB_ENTRY* entries, CATALYST_NUINT entry_capacity, CFINILIB_SECTION_EQUAL section_equal, void* context);

/** Finds a named section and returns its live numeric identifier. */
CFINILIB_API CATALYST_BOOL cfini_document_find_section(const CFINILIB_DOCUMENT* document, CFINILIB_SPAN name, CATALYST_NUINT* section);

/** Adds an absent section or resolves an existing equivalent name. */
CFINILIB_API CATALYST_RESULT cfini_document_add_section(CFINILIB_DOCUMENT* document, CFINILIB_SPAN name, CATALYST_NUINT* section);

/** Removes a named section and all its entries. */
CFINILIB_API CATALYST_BOOL cfini_document_remove_section(CFINILIB_DOCUMENT* document, CFINILIB_SPAN name);

/** Finds an exact key in the specified section or root. */
CFINILIB_API CATALYST_BOOL cfini_document_find_value(const CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE* value);

/** Sets or replaces the specified key's textual or explicit null value. */
CFINILIB_API CATALYST_RESULT cfini_document_set_value(CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE value);

/** Removes the specified entry and returns its former value. */
CFINILIB_API CATALYST_BOOL cfini_document_remove_value(CFINILIB_DOCUMENT* document, CATALYST_NUINT section, CFINILIB_SPAN key, CFINILIB_VALUE* value);

/** Converts ordered reader records into the mutable contents of an initially empty document. */
CFINILIB_API CATALYST_RESULT cfini_document_import(CFINILIB_DOCUMENT* document, const CATALYST_BYTE* input, const CFINILIB_RECORD* records, CATALYST_NUINT count, CATALYST_NUINT* record_offset);

/** Copies document structure independently while retaining borrowed text. */
CFINILIB_API CATALYST_RESULT cfini_document_copy(const CFINILIB_DOCUMENT* source, CFINILIB_DOCUMENT* destination);

/** Imports borrowed UTF-8 using the legacy debug INI grammar and exact section names. */
CFINILIB_API CATALYST_RESULT cfini_document_import_legacy_debug(CFINILIB_DOCUMENT* document, const CATALYST_BYTE* input, CATALYST_NUINT length, CATALYST_NUINT* error_offset);

/** Finds a legacy debug key in the root first and then in the requested section. */
CFINILIB_API CATALYST_BOOL cfini_document_find_legacy_debug_value(const CFINILIB_DOCUMENT* document, CFINILIB_SPAN section, CFINILIB_SPAN key, CFINILIB_VALUE* value);

#ifdef __cplusplus
}
#endif
#endif
