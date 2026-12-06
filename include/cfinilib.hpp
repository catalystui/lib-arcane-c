#ifndef CFINILIB_HPP
#define CFINILIB_HPP
#include "cfinilib.h"
#include "catalyst.hpp"

namespace catalyst {
    /** Identifies an INI section or entry record. */
    typedef CFINILIB_RECORD_KIND INI_RECORD_KIND;
    /** Indexes an ordered section or entry in the input byte range. */
    typedef CFINILIB_RECORD INI_RECORD;

    /** Section and entry constants for INI records. */
    enum {
        INI_RECORD_KIND_SECTION = CFINILIB_RECORD_KIND_SECTION,
        INI_RECORD_KIND_ENTRY   = CFINILIB_RECORD_KIND_ENTRY
    };

    /** Parse bounded UTF-8 INI input into caller-owned records in source order. */
    inline RESULT ini_read(const BYTE* input, NUINT length, INI_RECORD* records, NUINT capacity, NUINT* count, NUINT* error_offset) {
        return cfini_read(input, length, records, capacity, count, error_offset);
    }

    typedef CFINILIB_SPAN INI_SPAN;
    typedef CFINILIB_VALUE INI_VALUE;
    typedef CFINILIB_SECTION INI_SECTION;
    typedef CFINILIB_ENTRY INI_ENTRY;
    typedef CFINILIB_SECTION_EQUAL INI_SECTION_EQUAL;
    typedef CFINILIB_DOCUMENT INI_DOCUMENT;

    /** Initializes an empty INI document with caller-owned storage. */
    inline void ini_document_init(INI_DOCUMENT* document, INI_SECTION* sections, NUINT section_capacity, INI_ENTRY* entries, NUINT entry_capacity, INI_SECTION_EQUAL section_equal, void* context) {
        cfini_document_init(document, sections, section_capacity, entries, entry_capacity, section_equal, context);
    }

    /** Finds a named section and returns its live numeric identifier. */
    inline BOOL ini_document_find_section(const INI_DOCUMENT* document, INI_SPAN name, NUINT* section) {
        return cfini_document_find_section(document, name, section);
    }

    /** Adds an absent section or resolves an existing equivalent name. */
    inline RESULT ini_document_add_section(INI_DOCUMENT* document, INI_SPAN name, NUINT* section) {
        return cfini_document_add_section(document, name, section);
    }

    /** Removes a named section and all its entries. */
    inline BOOL ini_document_remove_section(INI_DOCUMENT* document, INI_SPAN name) {
        return cfini_document_remove_section(document, name);
    }

    /** Finds an exact key in the specified section or root. */
    inline BOOL ini_document_find_value(const INI_DOCUMENT* document, NUINT section, INI_SPAN key, INI_VALUE* value) {
        return cfini_document_find_value(document, section, key, value);
    }

    /** Sets or replaces the specified key's textual or explicit null value. */
    inline RESULT ini_document_set_value(INI_DOCUMENT* document, NUINT section, INI_SPAN key, INI_VALUE value) {
        return cfini_document_set_value(document, section, key, value);
    }

    /** Removes the specified entry and returns its former value. */
    inline BOOL ini_document_remove_value(INI_DOCUMENT* document, NUINT section, INI_SPAN key, INI_VALUE* value) {
        return cfini_document_remove_value(document, section, key, value);
    }

    /** Converts ordered reader records into the mutable contents of an initially empty document. */
    inline RESULT ini_document_import(INI_DOCUMENT* document, const BYTE* input, const INI_RECORD* records, NUINT count, NUINT* record_offset) {
        return cfini_document_import(document, input, records, count, record_offset);
    }

    /** Copies document structure independently while retaining borrowed text. */
    inline RESULT ini_document_copy(const INI_DOCUMENT* source, INI_DOCUMENT* destination) {
        return cfini_document_copy(source, destination);
    }
    /** Imports borrowed UTF-8 using the legacy debug INI grammar and exact section names. */
    inline RESULT ini_document_import_legacy_debug(INI_DOCUMENT* document, const BYTE* input, NUINT length, NUINT* error_offset) {
        return cfini_document_import_legacy_debug(document, input, length, error_offset);
    }

    /** Finds a legacy debug key in the root first and then in the requested section. */
    inline BOOL ini_document_find_legacy_debug_value(const INI_DOCUMENT* document, INI_SPAN section, INI_SPAN key, INI_VALUE* value) {
        return cfini_document_find_legacy_debug_value(document, section, key, value);
    }
}
#endif
