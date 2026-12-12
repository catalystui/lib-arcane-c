#ifndef CFXMLLIB_H
#define CFXMLLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CFXMLLIB_EXPORTS)
        #define CFXMLLIB_API __declspec(dllexport)
    #elif defined(CFXMLLIB_USE_DLL)
        #define CFXMLLIB_API __declspec(dllimport)
    #else
        #define CFXMLLIB_API
    #endif
#else
    #define CFXMLLIB_API
#endif

#define CFXMLLIB_NO_PARENT CATALYST_NUINT_MAX

/** Identifies an XML record in source order. */
typedef CATALYST_BYTE CFXMLLIB_RECORD_KIND;
enum {
    CFXMLLIB_RECORD_KIND_START     = 0x01,
    CFXMLLIB_RECORD_KIND_END       = 0x02,
    CFXMLLIB_RECORD_KIND_EMPTY     = 0x03,
    CFXMLLIB_RECORD_KIND_ATTRIBUTE = 0x04,
    CFXMLLIB_RECORD_KIND_TEXT      = 0x05,
    CFXMLLIB_RECORD_KIND_CDATA     = 0x06,
    CFXMLLIB_RECORD_KIND_COMMENT   = 0x07
};

/** Indexes one XML record and its borrowed input spans. */
typedef struct CFXMLLIB_RECORD {
    CFXMLLIB_RECORD_KIND kind;
    CATALYST_NUINT parent;
    CATALYST_NUINT name_offset;
    CATALYST_NUINT name_length;
    CATALYST_NUINT value_offset;
    CATALYST_NUINT value_length;
} CFXMLLIB_RECORD;

/** Read a bounded UTF-8 XML document into caller-owned records. */
CFXMLLIB_API CATALYST_RESULT cfxml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFXMLLIB_RECORD* records, CATALYST_NUINT capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);

#ifdef __cplusplus
}
#endif
#endif
