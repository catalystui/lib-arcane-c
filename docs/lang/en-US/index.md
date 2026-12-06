<div style="text-align:center;padding:1.4rem 0.65rem 1.15rem;margin-bottom:1.2rem;border-bottom:1px solid color-mix(in srgb, currentColor 15%, transparent);">

# Arcane

<p style="font-size:1.22em;font-weight:600;line-height:1.4;margin:0.75rem 0 0.35rem;">The universal translator between computers and people.</p>
<p style="font-style:italic;opacity:0.85;margin:0 0 1.2rem;">The file format library for CatalystUI.</p>

<div style="display:flex;flex-wrap:wrap;justify-content:center;align-items:center;gap:0.4rem;margin:0.4rem auto 1.2rem;">
<a href="https://github.com/catalystui/lib-arcane-c/blob/main/LICENSE"><img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square&amp;logo=apache&amp;logoColor=white" alt="License: Apache-2.0"></a>
<img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/badge/Interface-C%20ABI-00599C?style=flat-square&amp;logo=c&amp;logoColor=white" alt="Interface: C ABI">
<img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/badge/Build-CMake%204.3%2B-064F8C?style=flat-square&amp;logo=cmake&amp;logoColor=white" alt="Build: CMake 4.3+">
<a href="https://github.com/catalystui/lib-arcane-c/commits/main"><img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/github/last-commit/catalystui/lib-arcane-c/main?style=flat-square&amp;logo=github&amp;logoColor=white" alt="Last commit"></a>
<a href="https://github.com/catalystui/lib-arcane-c/actions/workflows/compile.yml"><img style="display:block;width:auto;height:20px;max-width:100% !important;padding:0 !important;margin:0;" src="https://img.shields.io/github/actions/workflow/status/catalystui/lib-arcane-c/compile.yml?branch=main&amp;style=flat-square&amp;logo=github&amp;logoColor=white" alt="Compile status"></a>
</div>

<div style="display:flex;flex-wrap:wrap;justify-content:center;align-items:center;gap:0.5rem 1.35rem;font-weight:600;margin:0.5rem 0 0.2rem;">

[View source on GitHub](https://github.com/catalystui/lib-arcane-c)

[Understand the design](assumptions/index.md)

[API Reference](api-reference/index.md)

</div>
</div>

Arcane provides portable C ABI contracts for reading, writing, and manipulating digital file formats. Built upon [Core](https://github.com/catalystui/lib-core-c) and the foundational concepts defined by [FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/) and [FRELSPEC](https://catalystui.org/specifications/languages/frelspec/), it focuses on the interpretation and structure of file data rather than the underlying storage mechanism.

Arcane aims to make structured file data accessible to CatalystUI applications through consistent, format-specific interfaces.

> [!NOTE]
> Arcane is in early development (1.0.0-alpha.1). Separate modules provide bounded UTF-8 readers for INI, JSON/JSONC, TOML, XML, and YAML. CFINILIB also supports caller-owned INI document lookup, editing, and structural snapshots. See each module's API reference for the supported subset. Writing is not implemented.

## Getting Started

You'll need Git, **CMake 4.3 or later**, and a C/C++ toolchain for your target.

Clone Arcane and list the available build presets:

```powershell
git clone --recurse-submodules https://github.com/catalystui/lib-arcane-c.git
Set-Location lib-arcane-c
cmake --list-presets
```

For example, on an Apple Silicon Mac with the required Xcode toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64
cmake --build --preset aclang17-darwin24.6-arm64-release
```

Already cloned? Run `git submodule update --init --recursive` to initialize the shared build infrastructure. CMake retrieves the pinned Core revision automatically when no Core targets have been provided by the parent project. Presets depend on the installed toolchain and do not guarantee runtime support.

The [compile workflow](https://github.com/catalystui/lib-arcane-c/actions/workflows/compile.yml) provides the repository's configured build checks.

### Core dependency

Arcane uses Core's exported CMake targets: parent-provided targets take precedence, otherwise CMake retrieves the pinned revision using `FetchContent`. To develop against an existing Core checkout, initialize its `cmake` submodule and configure Arcane with:

```powershell
cmake --preset aclang17-darwin24.6-arm64 "-DFETCHCONTENT_SOURCE_DIR_CATALYST-CORE=$((Resolve-Path ../lib-core-c).Path)"
```

Alternatively, select an installed Core package for a compatible target, configuration, and toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64 -DCATALYST_ARCANE_USE_INSTALLED_CORE=ON -DCMAKE_PREFIX_PATH="/path/to/core/package"
```

The shared `CATALYST_CORE_REVISION` cache variable allows a consuming project to select one source revision throughout its build graph. Core targets are available during configuration; no Arcane binary is produced until a file format module is implemented.

## AI-Assisted Development

Arcane is developed with AI assistance under human direction. The owner defines the model, requirements, and design decisions. All contributions follow the same correctness, maintainability, attribution, and licensing expectations; AI-assisted code is not necessarily reviewed independently line by line.

## License

Arcane is licensed under the [Apache License 2.0](https://github.com/catalystui/lib-arcane-c/blob/main/LICENSE).
