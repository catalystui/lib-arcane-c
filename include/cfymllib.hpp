#ifndef CFYMLLIB_HPP
#define CFYMLLIB_HPP
#include "cfymllib.h"
#include "catalyst.hpp"

namespace catalyst {
    /** Identifies a block YAML node. */
    typedef CFYMLLIB_KIND YAML_KIND;
    /** Identifies how a YAML source span represents text. */
    typedef CFYMLLIB_STYLE YAML_STYLE;
    /** Indexes text in the original YAML source. */
    typedef CFYMLLIB_SPAN YAML_SPAN;
    /** Indexes a YAML node and its ordered children. */
    typedef CFYMLLIB_RECORD YAML_RECORD;
    /** Provides scratch space for one active YAML block level. */
    typedef CFYMLLIB_FRAME YAML_FRAME;

    enum {
        YAML_KIND_EMPTY    = CFYMLLIB_KIND_EMPTY,
        YAML_KIND_STRING   = CFYMLLIB_KIND_STRING,
        YAML_KIND_MAPPING  = CFYMLLIB_KIND_MAPPING,
        YAML_KIND_SEQUENCE = CFYMLLIB_KIND_SEQUENCE,
        YAML_STYLE_ABSENT  = CFYMLLIB_STYLE_ABSENT,
        YAML_STYLE_PLAIN   = CFYMLLIB_STYLE_PLAIN,
        YAML_STYLE_SINGLE  = CFYMLLIB_STYLE_SINGLE,
        YAML_STYLE_DOUBLE  = CFYMLLIB_STYLE_DOUBLE
    };

    /** Read a bounded UTF-8 YAML configuration into caller-owned records. */
    inline RESULT yaml_read(const BYTE* input, NUINT length, YAML_RECORD* records, NUINT capacity, YAML_FRAME* scratch, NUINT depth_capacity, NUINT* count, NUINT* error_offset) {
        return cfyml_read(input, length, records, capacity, scratch, depth_capacity, count, error_offset);
    }
}
#endif
