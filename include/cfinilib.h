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

#ifdef __cplusplus
}
#endif
#endif
