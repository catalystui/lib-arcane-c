#ifndef CFYMLLIB_H
#define CFYMLLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CFYMLLIB_EXPORTS)
        #define CFYMLLIB_API __declspec(dllexport)
    #elif defined(CFYMLLIB_USE_DLL)
        #define CFYMLLIB_API __declspec(dllimport)
    #else
        #define CFYMLLIB_API
    #endif
#else
    #define CFYMLLIB_API
#endif

#define CFYMLLIB_NO_RECORD CATALYST_NUINT_MAX

/** Identifies a block YAML node. */
typedef CATALYST_BYTE CFYMLLIB_KIND;
enum {
    CFYMLLIB_KIND_EMPTY    = 0x01,
    CFYMLLIB_KIND_STRING   = 0x02,
    CFYMLLIB_KIND_MAPPING  = 0x03,
    CFYMLLIB_KIND_SEQUENCE = 0x04
};

/** Identifies how a YAML source span represents text. */
typedef CATALYST_BYTE CFYMLLIB_STYLE;
enum {
    CFYMLLIB_STYLE_ABSENT = 0x00,
    CFYMLLIB_STYLE_PLAIN  = 0x01,
    CFYMLLIB_STYLE_SINGLE = 0x02,
    CFYMLLIB_STYLE_DOUBLE = 0x03
};

/** Indexes text in the original YAML source. */
typedef struct CFYMLLIB_SPAN {
    CATALYST_NUINT offset;
    CATALYST_NUINT length;
    CFYMLLIB_STYLE style;
} CFYMLLIB_SPAN;

/** Indexes a YAML node and its ordered children. */
typedef struct CFYMLLIB_RECORD {
    CFYMLLIB_KIND kind;
    CFYMLLIB_SPAN key;
    CFYMLLIB_SPAN value;
    CATALYST_NUINT first_child;
    CATALYST_NUINT next_sibling;
} CFYMLLIB_RECORD;

/** Provides scratch space for one active YAML block level. */
typedef struct CFYMLLIB_FRAME {
    CATALYST_NUINT record;
    CATALYST_NUINT indent;
    CATALYST_NUINT last_child;
} CFYMLLIB_FRAME;

/** Read a bounded UTF-8 YAML configuration into caller-owned records. */
CFYMLLIB_API CATALYST_RESULT cfyml_read(const CATALYST_BYTE* input, CATALYST_NUINT length, CFYMLLIB_RECORD* records, CATALYST_NUINT capacity, CFYMLLIB_FRAME* scratch, CATALYST_NUINT depth_capacity, CATALYST_NUINT* count, CATALYST_NUINT* error_offset);

#ifdef __cplusplus
}
#endif
#endif
