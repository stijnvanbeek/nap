cmake_minimum_required(VERSION 3.19)

if (DEFINED CMAKE_BUILD_TYPE)
    if ("${CMAKE_BUILD_TYPE}" STREQUAL "Release" AND NOT CMAKE_OSX_ARCHITECTURES)
        # Universal2 is the release default; an explicitly passed CMAKE_OSX_ARCHITECTURES wins,
        # e.g. -DCMAKE_OSX_ARCHITECTURES=arm64 for arm64-only builds (libtorch is arm64-only)
        set(CMAKE_OSX_ARCHITECTURES arm64;x86_64)
    endif ()
endif ()

project(NAP)

set(NAP_ROOT ${CMAKE_CURRENT_LIST_DIR})

include(${NAP_ROOT}/cmake/setup.cmake)
include(${NAP_ROOT}/cmake/nap_utilities.cmake)

setup()

# Unit tests, enabled with -DNAP_BUILD_TESTS=ON. Must be set before the
# add_subdirectory() calls below: enable_testing() has to be in effect when
# the modules register their tests.
option(NAP_BUILD_TESTS "Build unit tests" OFF)
if (NAP_BUILD_TESTS)
    enable_testing()
endif ()

set(NAP_BUILD_CONTEXT source) # This is here just to guarantee backwards compatibility with 0.6 style NAP modules

add_subdirectory(utility)
add_subdirectory(rtti)
add_subdirectory(core)

# The napvst module (HostInfoService). Added before the modules and apps so
# the vst / vst_static targets exist for everything that links them
if (IS_DIRECTORY ${NAP_ROOT}/vst)
    add_subdirectory(vst)
else ()
    message(WARNING "vst directory not found, skipping the vst and vst_static targets")
endif ()

add_subdirectory_modules(system_modules)
add_subdirectory_modules(modules)
add_subdirectory_projects(apps)
add_subdirectory_projects(demos)

add_subdirectory(tools/fbxconverter)

if (DEFINED ENV{QT_DIR})
    add_subdirectory(qt)
    add_subdirectory(tools/napkin)
else ()
    message(WARNING "QT_DIR environment variable not provided, skipping napkin target. Set QT_DIR to Qt location to build Napkin.")
endif ()
