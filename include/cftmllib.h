#ifndef CFTMLLIB_H
#define CFTMLLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CFTMLLIB_EXPORTS)
        #define CFTMLLIB_API __declspec(dllexport)
    #elif defined(CFTMLLIB_USE_DLL)
        #define CFTMLLIB_API __declspec(dllimport)
    #else
        #define CFTMLLIB_API
    #endif
#else
    #define CFTMLLIB_API
#endif

/** Identifies a table declaration or the type of an assignment's value. */
typedef CATALYST_BYTE CFTMLLIB_RECORD_KIND;
enum {
    CFTMLLIB_RECORD_KIND_TABLE   = 0x01,
    CFTMLLIB_RECORD_KIND_STRING  = 0x02,
    CFTMLLIB_RECORD_KIND_BOOLEAN = 0x03,
    CFTMLLIB_RECORD_KIND_INTEGER = 0x04,
    CFTMLLIB_RECORD_KIND_FLOAT   = 0x05,
    CFTMLLIB_RECORD_KIND_ARRAY   = 0x06
};

/** Describes a statement and its source spans in an ordered TOML document. */
typedef struct CFTMLLIB_RECORD {
    CFTMLLIB_RECORD_KIND kind;
    CATALYST_NUINT table_offset;
    CATALYST_NUINT table_length;
    CATALYST_NUINT key_offset;
    CATALYST_NUINT key_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFTMLLIB_RECORD;

/** Read the bounded UTF-8 TOML configuration profile into caller-owned records. */
CFTMLLIB_API CATALYST_RESULT cftml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFTMLLIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);

#ifdef __cplusplus
}
#endif
#endif
