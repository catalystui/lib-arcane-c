#ifndef CFJSNLIB_H
#define CFJSNLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CFJSNLIB_EXPORTS)
        #define CFJSNLIB_API __declspec(dllexport)
    #elif defined(CFJSNLIB_USE_DLL)
        #define CFJSNLIB_API __declspec(dllimport)
    #else
        #define CFJSNLIB_API
    #endif
#else
    #define CFJSNLIB_API
#endif

/** Selects JSON syntax or explicitly enabled JSONC extensions. */
typedef CATALYST_BYTE CFJSNLIB_OPTIONS;
enum {
    CFJSNLIB_OPTIONS_JSON = 0x00,
    CFJSNLIB_OPTIONS_JSONC = 0x01,
    CFJSNLIB_OPTIONS_TRAILING_COMMAS = 0x02
};

/** Identifies the value represented by a record. */
typedef CATALYST_BYTE CFJSNLIB_RECORD_KIND;
enum {
    CFJSNLIB_RECORD_KIND_OBJECT = 0x01,
    CFJSNLIB_RECORD_KIND_ARRAY = 0x02,
    CFJSNLIB_RECORD_KIND_STRING = 0x03,
    CFJSNLIB_RECORD_KIND_NUMBER = 0x04,
    CFJSNLIB_RECORD_KIND_TRUE = 0x05,
    CFJSNLIB_RECORD_KIND_FALSE = 0x06,
    CFJSNLIB_RECORD_KIND_NULL = 0x07
};

/** Indexes a JSON value and its optional member name in the original input. */
typedef struct CFJSNLIB_RECORD {
    CFJSNLIB_RECORD_KIND kind;
    CATALYST_NUINT depth;
    CATALYST_NUINT name_offset;
    CATALYST_NUINT name_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFJSNLIB_RECORD;

/** Provides temporary storage for one open JSON container. */
typedef struct CFJSNLIB_FRAME {
    CATALYST_NUINT record_index;
    CATALYST_BYTE state;
} CFJSNLIB_FRAME;

/** Reads one bounded UTF-8 JSON value into caller-owned records and frames. */
CFJSNLIB_API CATALYST_RESULT cfjsn_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFJSNLIB_OPTIONS options, CFJSNLIB_RECORD* records, CATALYST_NUINT capacity, CFJSNLIB_FRAME* frames, CATALYST_NUINT frame_capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);

#ifdef __cplusplus
}
#endif
#endif
