#ifndef CFXMLLIB_HPP
#define CFXMLLIB_HPP
#include "cfxmllib.h"
#include "catalyst.hpp"

namespace catalyst {
    /** Identifies an XML record in source order. */
    typedef CFXMLLIB_RECORD_KIND XML_RECORD_KIND;
    /** Indexes one XML record and its borrowed input spans. */
    typedef CFXMLLIB_RECORD XML_RECORD;

    enum {
        XML_RECORD_KIND_START     = CFXMLLIB_RECORD_KIND_START,
        XML_RECORD_KIND_END       = CFXMLLIB_RECORD_KIND_END,
        XML_RECORD_KIND_EMPTY     = CFXMLLIB_RECORD_KIND_EMPTY,
        XML_RECORD_KIND_ATTRIBUTE = CFXMLLIB_RECORD_KIND_ATTRIBUTE,
        XML_RECORD_KIND_TEXT      = CFXMLLIB_RECORD_KIND_TEXT,
        XML_RECORD_KIND_CDATA     = CFXMLLIB_RECORD_KIND_CDATA,
        XML_RECORD_KIND_COMMENT   = CFXMLLIB_RECORD_KIND_COMMENT
    };

    /** Read a bounded UTF-8 XML document into caller-owned records. */
    inline RESULT xml_read(const BYTE* input, NUINT length, XML_RECORD* records, NUINT capacity, NUINT* count, NUINT* error_offset) {
        return cfxml_read(input, length, records, capacity, count, error_offset);
    }
}
#endif
