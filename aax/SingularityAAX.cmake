include_guard(GLOBAL)

option(AAX_BUILD_EXAMPLES "Build example plugins" OFF)
option(AAX_BUILD_TI_INTERFACE "Build TI interface" OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(
    aax
    URL "$ENV{HOME}/Downloads/aax-sdk-2-10-0.zip"
    EXCLUDE_FROM_ALL
)

FetchContent_MakeAvailable(aax)

find_package(AAX_SDK REQUIRED)

function(singularity_create_aax_plugin target)
    aax_plugin(
        TARGET_NAME ${target}_AAX
        OUTPUT_NAME ${target}_AAX
        COPYRIGHT_STRING "test 123"
        BUNDLE_IDENTIFIER com.singularity.myplugin
        ICON_FILE "${AAX_SDK_SOURCE_DIR}/Utilities/PlugIn.ico"
    )

    target_link_libraries(${target}_AAX PUBLIC ${target})
endfunction()
