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
set(CATALYST_CORE_REVISION "v1.0.0-beta.6" CACHE STRING "Core source revision")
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
        message(FATAL_ERROR "Arcane requires the Core target ${DEPENDENCY}.")
    endif()
endforeach()

function(configure_arcane_reader NAME)
    set(MODULE "${NAME}lib")
    string(TOUPPER "${MODULE}" MODULE_DEFINE)
    add_library(${MODULE}_shared SHARED)
    add_library(${MODULE}_static STATIC)
    configure_target(
        NAME ${NAME}
        TARGETS ${MODULE}_shared ${MODULE}_static
        SOURCES "src/${MODULE}.cpp"
    )
    target_compile_definitions(${MODULE}_shared PRIVATE ${MODULE_DEFINE}_EXPORTS INTERFACE ${MODULE_DEFINE}_USE_DLL)
    foreach(KIND shared static)
        set(TARGET_NAME "${MODULE}_${KIND}")
        target_include_directories(${TARGET_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")
        target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::catalyst PRIVATE Catalyst::catte_${KIND})
        add_library(Catalyst::${NAME}_${KIND} ALIAS ${TARGET_NAME})
    endforeach()
endfunction()

set(ARCANE_READERS cfini cfjsn cftml cfxml cfyml)
foreach(READER IN LISTS ARCANE_READERS)
    configure_arcane_reader(${READER})
endforeach()

if(CATALYST_ARCANE_BUILD_TESTS)
    define_test_executables()
    foreach(READER IN LISTS ARCANE_READERS)
        target_link_libraries(test_${READER}lib PRIVATE Catalyst::${READER}_static)
    endforeach()
endif()
