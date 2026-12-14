cmake_minimum_required(VERSION 3.22)

if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "macOS architectures" FORCE)
endif()

project(StretchIt VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(STRETCH_IT_JUCE_PATH "" CACHE PATH "Existing JUCE checkout")
if(NOT STRETCH_IT_JUCE_PATH AND EXISTS "/Users/ralphserpe/Developer/JUCE/CMakeLists.txt")
    set(STRETCH_IT_JUCE_PATH "/Users/ralphserpe/Developer/JUCE")
endif()

if(STRETCH_IT_JUCE_PATH)
    add_subdirectory("${STRETCH_IT_JUCE_PATH}" "${CMAKE_BINARY_DIR}/juce-src" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.17
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(StretchIt
    COMPANY_NAME "Dreamvine"
    COMPANY_COPYRIGHT "Dreamvine"
    BUNDLE_ID com.dreamvine.stretchit
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Drvn
    PLUGIN_CODE StIt
    FORMATS AU
    PRODUCT_NAME "Stretch It"
    PLUGIN_NAME "Stretch It"
    DESCRIPTION "Spectral time stretch"
    AU_MAIN_TYPE kAudioUnitType_Effect
    AU_EXPORT_PREFIX StretchItAU
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

target_sources(StretchIt
    PRIVATE
        Source/StretchEngine.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_include_directories(StretchIt PRIVATE Source)

target_compile_definitions(StretchIt
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(StretchIt
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

if(APPLE)
    target_link_libraries(StretchIt PRIVATE "-framework Accelerate")
    set_target_properties(StretchIt PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "-"
        XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED NO
    )
endif()

add_executable(StretchItSmoke EXCLUDE_FROM_ALL
    Tests/smoke.cpp
    Source/StretchEngine.cpp
)
target_include_directories(StretchItSmoke PRIVATE Source)
target_compile_features(StretchItSmoke PRIVATE cxx_std_20)
if(APPLE)
    target_link_libraries(StretchItSmoke PRIVATE "-framework Accelerate")
endif()

option(STRETCHIT_BUILD_DSP_TESTS "Build Stretch It DSP tests" ON)
if(STRETCHIT_BUILD_DSP_TESTS)
    add_executable(StretchItModuleTests
        tests/module_tests.cpp
        Source/StretchEngine.cpp
    )
    target_include_directories(StretchItModuleTests PRIVATE Source tests)
    target_compile_features(StretchItModuleTests PRIVATE cxx_std_20)
    if(APPLE)
        target_link_libraries(StretchItModuleTests PRIVATE "-framework Accelerate")
    else()
        target_include_directories(StretchItModuleTests PRIVATE tests/linux-accelerate)
    endif()

    if(APPLE)
        add_executable(StretchItEngineTests
            tests/engine_tests.cpp
            Source/StretchEngine.cpp
        )
        target_include_directories(StretchItEngineTests PRIVATE Source tests)
        target_compile_features(StretchItEngineTests PRIVATE cxx_std_20)
        target_link_libraries(StretchItEngineTests PRIVATE "-framework Accelerate")
    endif()

    enable_testing()
    add_test(NAME StretchItModuleTests COMMAND StretchItModuleTests)
    if(APPLE)
        add_test(NAME StretchItEngineTests COMMAND StretchItEngineTests)
    endif()
endif()
