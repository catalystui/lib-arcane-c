cmake_minimum_required(VERSION 4.3.0)
project(arcane C CXX)
if(PROJECT_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()
include("${PROJECT_SOURCE_DIR}/cmake/CMakeInit.cmake" REQUIRED)
metadata("arcane" 1 0 0 "alpha.1" "Reusable C ABI modules for CatalystUI.")
configure("${TARGET_VENDOR}" "${TARGET_SYSTEM}" "${TARGET_ARCHITECTURE}")
define("cmake/CMakeConfig.h" "cmakecfg.h")

# Reuse parent-provided Core targets, or select source or installed consumption.
option(CATALYST_ARCANE_USE_INSTALLED_CORE "Consume an installed catalyst-core package" OFF)
set(CATALYST_CORE_REVISION "cf4ff4af2993a0dea9732c4284752ac81ef7be0a" CACHE STRING "Core source revision")
if(NOT TARGET Catalyst::catalyst)
    if(CATALYST_ARCANE_USE_INSTALLED_CORE)
        find_package(catalyst-core 1.0.0 EXACT CONFIG REQUIRED GLOBAL)
    else()
        include(FetchContent)
        # An explicitly requested full Core installation needs every module.
        set(CORE_FETCH_OPTIONS EXCLUDE_FROM_ALL)
        if(CATALYST_CORE_INSTALL)
            set(CORE_FETCH_OPTIONS "")
        endif()
        FetchContent_Declare(
            catalyst-core
            GIT_REPOSITORY https://github.com/catalystui/lib-core-c.git
            GIT_TAG "${CATALYST_CORE_REVISION}"
            GIT_SUBMODULES cmake
            ${CORE_FETCH_OPTIONS}
        )
        FetchContent_MakeAvailable(catalyst-core)
    endif()
endif()
if(NOT TARGET Catalyst::catalyst)
    message(FATAL_ERROR "Arcane requires the Core target Catalyst::catalyst.")
endif()

# Module targets and their specific Core dependencies will be defined here.
