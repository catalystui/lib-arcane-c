cmake_minimum_required(VERSION 4.3.0)
project(arcane C CXX)
if(PROJECT_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()
include("${PROJECT_SOURCE_DIR}/cmake/CMakeInit.cmake" REQUIRED)
metadata("arcane" 1 0 0 "alpha.1" "Reusable C ABI modules for CatalystUI.")
configure("${TARGET_VENDOR}" "${TARGET_SYSTEM}" "${TARGET_ARCHITECTURE}")
define("cmake/CMakeConfig.h" "cmakecfg.h")

option(CATALYST_ARCANE_BUILD_TESTS "Build Arcane's standalone verification programs" ${PROJECT_IS_TOP_LEVEL})

# Reuse parent-provided Core targets, or select source or installed consumption.
option(CATALYST_ARCANE_USE_INSTALLED_CORE "Consume an installed catalyst-core package" OFF)
set(CATALYST_CORE_REVISION "v1.0.0-beta.5" CACHE STRING "Core source revision")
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

foreach(DEPENDENCY Catalyst::catte_static Catalyst::catte_shared)
    if(NOT TARGET ${DEPENDENCY})
        message(FATAL_ERROR "CFXMLLIB requires the Core target ${DEPENDENCY}.")
    endif()
endforeach()

add_library(cfxmllib_shared SHARED)
add_library(cfxmllib_static STATIC)
configure_target(
    NAME cfxml
    TARGETS cfxmllib_shared cfxmllib_static
    SOURCES src/cfxmllib.cpp
)
target_compile_definitions(cfxmllib_shared PRIVATE CFXMLLIB_EXPORTS INTERFACE CFXMLLIB_USE_DLL)
foreach(KIND shared static)
    set(TARGET_NAME "cfxmllib_${KIND}")
    target_include_directories(${TARGET_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")
    target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::catalyst PRIVATE Catalyst::catte_${KIND})
    add_library(Catalyst::cfxml_${KIND} ALIAS ${TARGET_NAME})
endforeach()

if(CATALYST_ARCANE_BUILD_TESTS)
    define_test_executables()
    target_link_libraries(test_cfxmllib PRIVATE Catalyst::cfxml_static)
endif()
