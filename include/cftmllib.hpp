#ifndef CFTMLLIB_HPP
#define CFTMLLIB_HPP
#include "cftmllib.h"
#include "catalyst.hpp"

namespace catalyst {
    /** Identifies a table declaration or the type of an assignment's value. */
    typedef CFTMLLIB_RECORD_KIND TOML_RECORD_KIND;
    /** Describes a statement and its source spans in an ordered TOML document. */
    typedef CFTMLLIB_RECORD TOML_RECORD;

    /** Table declaration and assignment value kinds. */
    enum {
        TOML_RECORD_KIND_TABLE   = CFTMLLIB_RECORD_KIND_TABLE,
        TOML_RECORD_KIND_STRING  = CFTMLLIB_RECORD_KIND_STRING,
        TOML_RECORD_KIND_BOOLEAN = CFTMLLIB_RECORD_KIND_BOOLEAN,
        TOML_RECORD_KIND_INTEGER = CFTMLLIB_RECORD_KIND_INTEGER,
        TOML_RECORD_KIND_FLOAT   = CFTMLLIB_RECORD_KIND_FLOAT,
        TOML_RECORD_KIND_ARRAY   = CFTMLLIB_RECORD_KIND_ARRAY
    };

    /** Read the bounded UTF-8 TOML configuration profile into caller-owned records. */
    inline RESULT toml_read(const BYTE* input, NUINT length, TOML_RECORD* records, NUINT capacity, NUINT* count, NUINT* error_offset) {
        return cftml_read(input, length, records, capacity, count, error_offset);
    }
}
#endif
