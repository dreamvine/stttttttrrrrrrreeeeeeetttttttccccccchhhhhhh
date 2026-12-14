# Stretch It DSP tests. The plugin build can add this directory.
cmake_minimum_required(VERSION 3.16)

add_executable(stretchit_module_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/module_tests.cpp
)
target_include_directories(stretchit_module_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STRETCHIT_ENGINE_INCLUDE_DIRS}
)
target_compile_features(stretchit_module_tests PRIVATE cxx_std_17)
if(STRETCHIT_MODULE_SOURCES)
    target_sources(stretchit_module_tests PRIVATE ${STRETCHIT_MODULE_SOURCES})
endif()

add_executable(stretchit_engine_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/engine_tests.cpp
)
target_include_directories(stretchit_engine_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STRETCHIT_ENGINE_INCLUDE_DIRS}
)
target_compile_features(stretchit_engine_tests PRIVATE cxx_std_17)
if(STRETCHIT_ENGINE_SOURCES)
    target_sources(stretchit_engine_tests PRIVATE ${STRETCHIT_ENGINE_SOURCES})
endif()
if(APPLE)
    target_link_libraries(stretchit_engine_tests PRIVATE "-framework Accelerate")
endif()

if(STRETCHIT_PROCESSOR_HEADER AND TARGET StretchIt)
    add_executable(stretchit_processor_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/processor_tests.cpp
    )
    target_compile_definitions(stretchit_processor_tests PRIVATE
        STRETCHIT_PROCESSOR_HEADER="${STRETCHIT_PROCESSOR_HEADER}"
    )
    target_link_libraries(stretchit_processor_tests PRIVATE StretchIt)
endif()

enable_testing()
add_test(NAME stretchit_module_tests COMMAND stretchit_module_tests)
add_test(NAME stretchit_engine_tests COMMAND stretchit_engine_tests)
