#ifndef CFJSNLIB_HPP
#define CFJSNLIB_HPP
#include "cfjsnlib.h"
#include "catalyst.hpp"

namespace catalyst {
    /** Selects JSON syntax or explicitly enabled JSONC extensions. */
    typedef CFJSNLIB_OPTIONS JSON_OPTIONS;
    /** Identifies the value represented by a record. */
    typedef CFJSNLIB_RECORD_KIND JSON_RECORD_KIND;
    /** Indexes a JSON value and its optional member name in the original input. */
    typedef CFJSNLIB_RECORD JSON_RECORD;
    /** Provides temporary storage for one open JSON container. */
    typedef CFJSNLIB_FRAME JSON_FRAME;

    /** JSON syntax options. */
    enum {
        JSON_OPTIONS_JSON = CFJSNLIB_OPTIONS_JSON,
        JSON_OPTIONS_JSONC = CFJSNLIB_OPTIONS_JSONC,
        JSON_OPTIONS_TRAILING_COMMAS = CFJSNLIB_OPTIONS_TRAILING_COMMAS
    };

    /** JSON value kinds. */
    enum {
        JSON_RECORD_KIND_OBJECT = CFJSNLIB_RECORD_KIND_OBJECT,
        JSON_RECORD_KIND_ARRAY = CFJSNLIB_RECORD_KIND_ARRAY,
        JSON_RECORD_KIND_STRING = CFJSNLIB_RECORD_KIND_STRING,
        JSON_RECORD_KIND_NUMBER = CFJSNLIB_RECORD_KIND_NUMBER,
        JSON_RECORD_KIND_TRUE = CFJSNLIB_RECORD_KIND_TRUE,
        JSON_RECORD_KIND_FALSE = CFJSNLIB_RECORD_KIND_FALSE,
        JSON_RECORD_KIND_NULL = CFJSNLIB_RECORD_KIND_NULL
    };

    /** Reads one bounded UTF-8 JSON value into caller-owned records and frames. */
    inline RESULT json_read(const BYTE* input, NUINT length, JSON_OPTIONS options, JSON_RECORD* records, NUINT capacity, JSON_FRAME* frames, NUINT frame_capacity, NUINT* count, NUINT* error_offset) {
        return cfjsn_read(input, length, options, records, capacity, frames, frame_capacity, count, error_offset);
    }
}
#endif
