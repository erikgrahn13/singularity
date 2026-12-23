include_guard(GLOBAL)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH _singularity_root_dir)
set(SINGULARITY_ROOT_DIR "${_singularity_root_dir}" CACHE INTERNAL "" FORCE)

if(WIN32)
    add_library(WebView2::WebView2 STATIC IMPORTED GLOBAL)

    set_target_properties(WebView2::WebView2 PROPERTIES
        IMPORTED_LOCATION
            "${webview2_SOURCE_DIR}/build/native/x64/WebView2LoaderStatic.lib"
        INTERFACE_INCLUDE_DIRECTORIES
            "${webview2_SOURCE_DIR}/build/native/include"
        INTERFACE_LINK_LIBRARIES
            "version;shlwapi;ole32"
    )

    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )

    FetchContent_MakeAvailable(nlohmann_json)
endif()

function(singularity_create_plugin target)
    set(oneValueArgs
        VENDOR BUNDLE_ID URL EMAIL PLUGIN_CLASS PLUGIN_CLASS_HEADER PLUGIN_NAME ICON)
    set(multiValueArgs SOURCES SHADERS FORMATS RESOURCES DATA_RESOURCES)

    cmake_parse_arguments(PARAMS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    set(CMAKE_POSITION_INDEPENDENT_CODE ON)

    add_library(${target} STATIC
        ${SINGULARITY_ROOT_DIR}/SingularityEditor3.h
        ${SINGULARITY_ROOT_DIR}/SingularityEditor3.cpp
        ${SINGULARITY_ROOT_DIR}/platform/IWebView.h
    )

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_sources(${target} PRIVATE
            ${SINGULARITY_ROOT_DIR}/platform/X11WebView.h
            ${SINGULARITY_ROOT_DIR}/platform/X11WebView.cpp
        )

        find_package(PkgConfig REQUIRED)
        pkg_check_modules(WEBKITGTK REQUIRED IMPORTED_TARGET
            gtk+-3.0
            webkit2gtk-4.1
        )

        target_link_libraries(${target} PRIVATE
            PkgConfig::WEBKITGTK
            ${CMAKE_DL_LIBS}
        )
    elseif(APPLE)
        target_sources(${target} PRIVATE
            ${SINGULARITY_ROOT_DIR}/platform/MacWebView.h
            ${SINGULARITY_ROOT_DIR}/platform/MacWebView.mm
        )

        set_property(
            SOURCE "${SINGULARITY_ROOT_DIR}/platform/MacWebView.mm"
            APPEND PROPERTY COMPILE_OPTIONS -fobjc-arc
        )

        target_link_libraries(${target} PRIVATE
            "-framework AppKit"
            "-framework WebKit"
        )
    elseif(WIN32)
        target_sources(${target} PRIVATE
            ${SINGULARITY_ROOT_DIR}/platform/WinWebView.h
            ${SINGULARITY_ROOT_DIR}/platform/WinWebView.cpp
        )

        target_link_libraries(${target} PRIVATE
            WebView2::WebView2
            nlohmann_json
        )
    endif()

    target_include_directories(${target} PUBLIC
        "${SINGULARITY_ROOT_DIR}"
    )

    target_compile_definitions(${target} PUBLIC
        PLUGIN_NAME="${PARAMS_PLUGIN_NAME}"
        PLUGIN_CLASS_HEADER="${PARAMS_PLUGIN_CLASS_HEADER}"
        PLUGIN_CLASS=${PARAMS_PLUGIN_CLASS}
    )

    target_compile_features(${target} PUBLIC cxx_std_23)

    foreach(FORMAT IN LISTS PARAMS_FORMATS)
        if(FORMAT STREQUAL "APP")
            include("${SINGULARITY_ROOT_DIR}/standalone/SingularityApp.cmake")
            singularity_create_app_plugin(${target})
        elseif(FORMAT STREQUAL "VST3")
            include("${SINGULARITY_ROOT_DIR}/vst3/SingularityVst3.cmake")
            singularity_create_vst3_plugin(${target}
                PLUGIN_TITLE "${PARAMS_PLUGIN_NAME}"
            )
        elseif(FORMAT STREQUAL "CLAP")
            include("${SINGULARITY_ROOT_DIR}/clap/SingularityClap.cmake")
            singularity_create_clap_plugin(${target})
        endif()
    endforeach()
endfunction()
