cmake_minimum_required(VERSION 3.20)

project(Singularity LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJCXX)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
include(SingularityPlugin)

if(WIN32)
    include(FetchContent)

    FetchContent_Declare(
        webview2
        URL https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/1.0.2849.39
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )

    FetchContent_MakeAvailable(webview2)
endif()

option(SINGULARITY_BUILD_EXAMPLES "Build the bundled example projects" OFF)

if(SINGULARITY_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
