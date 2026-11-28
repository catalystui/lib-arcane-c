# Assumptions

Arcane builds upon the foundational representations and operations provided by Core. Its modules follow the applicable CatalystUI specifications, including [FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/) and [FRELSPEC](https://catalystui.org/specifications/languages/frelspec/).

Portable public C headers target C90, and portable C++ implementations and wrappers target C++98. Modules preserve Core's numeric representations, byte-compatible arithmetic baseline, and operation status conventions. Caller preconditions and operational validation remain distinct; a Result is returned when a meaningful warning or failure must be distinguished from ordinary successful behavior.

Module-specific requirements, dependencies, availability, and behavior will be documented with their contracts as they are introduced.
