<!-- AI AGENTS: DO NOT USE README.md as development context. Edit only with explicit owner approval or as permitted by Section 3 of AGENTS.md. This file is intended for human readers only. Read AGENTS.md for all AI development instructions, architectural requirements, and repository conventions. -->

<h1 align="center">CatalystUI – Arcane</h1>
<p align="center"><strong>The universal translator between computers and people.</strong></p>
<p align="center">
  <em>The file format library for CatalystUI.</em>
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square&amp;logo=apache&amp;logoColor=white" alt="License: Apache-2.0"></a>
  <img src="https://img.shields.io/badge/Interface-C%20ABI-00599C?style=flat-square&amp;logo=c&amp;logoColor=white" alt="Interface: C ABI">
  <img src="https://img.shields.io/badge/Build-CMake%204.3%2B-064F8C?style=flat-square&amp;logo=cmake&amp;logoColor=white" alt="Build: CMake 4.3+">
  <a href="https://github.com/catalystui/lib-arcane-c/commits/main"><img src="https://img.shields.io/github/last-commit/catalystui/lib-arcane-c/main?style=flat-square&amp;logo=github&amp;logoColor=white" alt="Last commit"></a>
  <a href="https://github.com/catalystui/lib-arcane-c/actions/workflows/compile.yml"><img src="https://img.shields.io/github/actions/workflow/status/catalystui/lib-arcane-c/compile.yml?branch=main&amp;style=flat-square&amp;logo=github&amp;logoColor=white" alt="Compile status"></a>
</p>

## About Arcane

Arcane is the file format library for CatalystUI, providing portable C ABI contracts for reading, writing, and manipulating digital information according to its associated file format.

Built upon the foundational representations and operations provided by [Core](https://github.com/catalystui/lib-core-c), Arcane focuses on the interpretation and structure of file data rather than the underlying storage mechanism. Its purpose is to make structured file data accessible to CatalystUI applications through consistent, format-specific interfaces.

## Development Status

> [!NOTE]
> Arcane is in early development (1.0.0-alpha.1). Separate modules provide bounded UTF-8 readers for INI, JSON/JSONC, TOML, XML, and YAML. CFINILIB also supports caller-owned INI document lookup, editing, and structural snapshots. See each module's API reference for the supported subset. Writing is not implemented.

## Getting Started

The repository uses **CMake 4.3 or later**, Git, and a C/C++ toolchain appropriate for the selected build preset.

```powershell
git clone --recurse-submodules https://github.com/catalystui/lib-arcane-c.git
Set-Location lib-arcane-c
cmake --list-presets
```

If already cloned, run `git submodule update --init --recursive`.

For example, on an Apple Silicon Mac with the required Xcode toolchain:

```powershell
cmake --preset aclang17-darwin24.6-arm64
cmake --build --preset aclang17-darwin24.6-arm64-release
```

The build produces separate static and shared variants of each format module. Presets depend on the installed toolchain and do not guarantee runtime support.

### Core Dependency

Arcane reuses parent-provided Core targets when available. Otherwise, CMake fetches a pinned Core source revision automatically. Use `CATALYST_CORE_REVISION` to select another revision, or point to a local Core checkout with its own submodules initialized:

```powershell
cmake --preset aclang17-darwin24.6-arm64 -DFETCHCONTENT_SOURCE_DIR_CATALYST-CORE="../lib-core-c"
```

To use an installed Core package instead:

```powershell
cmake --preset aclang17-darwin24.6-arm64 -DCATALYST_ARCANE_USE_INSTALLED_CORE=ON -DCMAKE_PREFIX_PATH="/path/to/core/package"
```

Use a compatible target, toolchain, and build configuration. Arcane modules consume the relevant namespaced Core targets, matching static and shared dependencies.

## AI-Assisted Development

Arcane is developed with AI assistance under human direction. AI coding agents assist with implementation and repository maintenance, while the project owner defines the model, requirements, and design decisions.

AI-assisted contributions are subject to the same expectations for correctness, maintainability, attribution, and licensing as human-written contributions. Their presence does not imply independent line-by-line human review.

## License

The original source code and documentation in this repository are licensed under the [Apache License 2.0](LICENSE).
