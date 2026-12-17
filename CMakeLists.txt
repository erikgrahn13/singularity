cmake_minimum_required(VERSION 3.20)

project(Singularity LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJCXX)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
include(SingularityPlugin)

option(SINGULARITY_BUILD_EXAMPLES "Build the bundled example projects" OFF)

if(SINGULARITY_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
