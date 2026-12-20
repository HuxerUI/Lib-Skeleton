cmake_minimum_required(VERSION 3.20)

if (CMAKE_HOST_APPLE AND (NOT CMAKE_SYSTEM_NAME OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        AND NOT CMAKE_TOOLCHAIN_FILE AND "$ENV{CMAKE_TOOLCHAIN_FILE}" STREQUAL ""
        AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET AND "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS deployment target")
endif ()

project(lib_skeleton VERSION 0.1.0 LANGUAGES NONE)
option(HUXERUI_SKELETON_BUILD_TESTS "Build windowless skeleton tests" OFF)
include("${CMAKE_CURRENT_SOURCE_DIR}/HuxerUIProject.cmake")

huxerui_add_library(huxerui_skeleton
        SOURCES src/skeleton.cpp src/placeholders.cpp
        PUBLIC_INCLUDES
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
            "$<INSTALL_INTERFACE:include>"
)
add_library(HuxerUI::Skeleton ALIAS huxerui_skeleton)

if (HUXERUI_SKELETON_BUILD_TESTS AND NOT HUXERUI_LIBRARY_GRAPH_ONLY)
    if (NOT TARGET HuxerUI::testing)
        find_package(HuxerUI CONFIG REQUIRED COMPONENTS static testing)
    endif ()
    enable_testing()
    add_executable(skeleton_tests tests/skeleton_tests.cpp)
    target_compile_features(skeleton_tests PRIVATE cxx_std_20)
    target_link_libraries(skeleton_tests PRIVATE HuxerUI::Skeleton HuxerUI::testing HuxerUI::huxerui_static)
    add_test(NAME skeleton_tests COMMAND skeleton_tests)
endif ()
