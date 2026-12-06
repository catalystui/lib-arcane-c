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
}
#endif
