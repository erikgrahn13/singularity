include_guard(GLOBAL)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH _singularity_root_dir)
set(SINGULARITY_ROOT_DIR "${_singularity_root_dir}" CACHE INTERNAL "" FORCE)

include(FetchContent)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_BUILD_TYPE STREQUAL "Release")
    FetchContent_Declare(
        patchelf_0191
        URL
            "https://github.com/NixOS/patchelf/releases/download/0.19.1/patchelf-0.19.1-x86_64.tar.gz"
        URL_HASH
            SHA256=a6818fef80128fb354423234ecacdcca3e993913d774e5d8346bc63f70fed4cf
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )

    FetchContent_MakeAvailable(patchelf_0191)

    set(QT_DEPLOY_PATCHELF_EXECUTABLE "${patchelf_0191_SOURCE_DIR}/bin/patchelf" CACHE FILEPATH "patchelf used by Qt deployment")
    set(QT_DEPLOY_USE_PATCHELF ON CACHE BOOL "Use patchelf during Qt deployment")

    file(CHMOD "${QT_DEPLOY_PATCHELF_EXECUTABLE}"
        PERMISSIONS
            OWNER_READ OWNER_WRITE OWNER_EXECUTE
            GROUP_READ GROUP_EXECUTE
            WORLD_READ WORLD_EXECUTE
    )
endif()

function(_singularity_create_plugin target)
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

        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>"
        )

        target_link_libraries(${target} PRIVATE
            "-framework AppKit"
            "-framework WebKit"
        )
    endif()

    target_include_directories(${target} PUBLIC
        "${SINGULARITY_ROOT_DIR}"
    )

    target_compile_definitions(${target} PUBLIC
        PLUGIN_NAME="${pluginTitle}"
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
                PLUGIN_TITLE "${pluginTitle}"
            )
        elseif(FORMAT STREQUAL "CLAP")
            include("${SINGULARITY_ROOT_DIR}/clap/SingularityClap.cmake")
            singularity_create_clap_plugin(${target})
        endif()
    endforeach()

    
endfunction()

function(_singularity_create_plugin_qt target)
    set(oneValueArgs
        VENDOR BUNDLE_ID URL EMAIL PLUGIN_CLASS PLUGIN_CLASS_HEADER PLUGIN_NAME ICON
        CAPI_SDK_DIR CAPI_MAX_BLOCK_SIZE CAPI_STACK_SIZE)
    set(multiValueArgs SOURCES QML_FILES SHADERS FORMATS RESOURCES DATA_RESOURCES CAPI_INCLUDE_DIRS)

    # Parse the arguments
    cmake_parse_arguments(PARAMS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(PARAMS_PLUGIN_NAME)
        set(pluginTitle "${PARAMS_PLUGIN_NAME}")
    else()
        set(pluginTitle "${target}")
    endif()

    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(PLUGIN_VIEW "${SINGULARITY_ROOT_DIR}/PluginView.qml")

    set_source_files_properties(
        "${PLUGIN_VIEW}"
        PROPERTIES
            QT_RESOURCE_ALIAS "PluginView.qml"
    )

    set(qmlModuleUri "Singularity.${target}")
    string(REPLACE "." "/" qmlModulePath "${qmlModuleUri}")

    qt_add_qml_module(${target}
        STATIC
        URI "${qmlModuleUri}"
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${qmlModulePath}"
        NO_PLUGIN
        SOURCES
            ${SINGULARITY_ROOT_DIR}/SingularityEditor2.h
            ${SINGULARITY_ROOT_DIR}/SingularityEditor2.cpp
        QML_FILES
            ${PLUGIN_VIEW}
            Main.qml
            ${PARAMS_QML_FILES}
        RESOURCES
            ${PARAMS_RESOURCES}
    )

    if(PARAMS_SHADERS)
        qt_add_shaders(${PROJECT_NAME} ExampleEffectShaders
            PREFIX "/shaders"
            BASE "${CMAKE_CURRENT_SOURCE_DIR}/.."
            FILES
                ${PARAMS_SHADERS}
            OPTIMIZED
        )
    endif()

    if(PARAMS_DATA_RESOURCES)
        qt_add_resources(${PROJECT_NAME} "${PROJECT_NAME}DataResources"
            PREFIX "/data_resources"
            FILES ${PARAMS_DATA_RESOURCES}
        )
    endif()

    target_link_libraries(${target} PUBLIC
        Qt6::Quick
    )

    target_include_directories(${target} PUBLIC
        "${SINGULARITY_ROOT_DIR}"
    )

    target_compile_definitions(${target} PUBLIC
        PLUGIN_NAME="${pluginTitle}"
        PLUGIN_CLASS_HEADER="${PARAMS_PLUGIN_CLASS_HEADER}"
        PLUGIN_CLASS=${PARAMS_PLUGIN_CLASS}
        SINGULARITY_QML_MODULE_URI="${qmlModuleUri}"
        $<$<CONFIG:Debug>:QT_QML_DEBUG>
        $<$<CONFIG:Debug>:SINGULARITY_QML_SOURCE_FILE="${CMAKE_CURRENT_SOURCE_DIR}/Main.qml">
    )

    target_compile_features(${target} PUBLIC cxx_std_23)

    foreach(FORMAT IN LISTS PARAMS_FORMATS)
        if(FORMAT STREQUAL "APP")
            include("${SINGULARITY_ROOT_DIR}/standalone/SingularityApp.cmake")
            singularity_create_app_plugin(${target})
        elseif(FORMAT STREQUAL "VST3")
            include("${SINGULARITY_ROOT_DIR}/vst3/SingularityVst3.cmake")
            singularity_create_vst3_plugin(${target}
                PLUGIN_TITLE "${pluginTitle}"
            )
        elseif(FORMAT STREQUAL "CLAP")
            include("${SINGULARITY_ROOT_DIR}/clap/SingularityClap.cmake")
            singularity_create_clap_plugin(${target})
        endif()
    endforeach()
endfunction()

macro(singularity_create_plugin target)
    # find_package(Qt6 6.10 REQUIRED COMPONENTS Quick ShaderTools)
    # qt_standard_project_setup(REQUIRES 6.10)
    _singularity_create_plugin(${target} ${ARGN})
endmacro()
