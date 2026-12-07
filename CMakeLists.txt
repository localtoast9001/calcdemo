cmake_minimum_required(VERSION 3.15)

project(calcdemo LANGUAGES CXX)

find_program(LLVM_CONFIG_EXECUTABLE NAMES llvm-config)
if(NOT LLVM_CONFIG_EXECUTABLE)
    message(FATAL_ERROR "llvm-config not found; install LLVM development tools or set LLVM_CONFIG_EXECUTABLE")
endif()

execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --cxxflags
    RESULT_VARIABLE LLVM_CXXFLAGS_RESULT
    OUTPUT_VARIABLE LLVM_CXXFLAGS
    ERROR_VARIABLE LLVM_CXXFLAGS_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT LLVM_CXXFLAGS_RESULT STREQUAL "0")
    message(FATAL_ERROR "llvm-config --cxxflags failed: ${LLVM_CXXFLAGS_ERROR}")
endif()
separate_arguments(LLVM_CXXFLAGS UNIX_COMMAND "${LLVM_CXXFLAGS}")

execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --includedir
    RESULT_VARIABLE LLVM_INCLUDE_DIR_RESULT
    OUTPUT_VARIABLE LLVM_INCLUDE_DIR
    ERROR_VARIABLE LLVM_INCLUDE_DIR_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT LLVM_INCLUDE_DIR_RESULT STREQUAL "0")
    message(FATAL_ERROR "llvm-config --includedir failed: ${LLVM_INCLUDE_DIR_ERROR}")
endif()
list(REMOVE_ITEM LLVM_CXXFLAGS "-I${LLVM_INCLUDE_DIR}")

execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --ldflags --system-libs --libs core
    RESULT_VARIABLE LLVM_LDFLAGS_RESULT
    OUTPUT_VARIABLE LLVM_LDFLAGS
    ERROR_VARIABLE LLVM_LDFLAGS_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT LLVM_LDFLAGS_RESULT STREQUAL "0")
    message(FATAL_ERROR "llvm-config linker flags failed: ${LLVM_LDFLAGS_ERROR}")
endif()
separate_arguments(LLVM_LDFLAGS UNIX_COMMAND "${LLVM_LDFLAGS}")

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

file(GLOB CALCDEMO_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_executable(calcdemo ${CALCDEMO_SOURCES})
set_target_properties(calcdemo PROPERTIES ENABLE_EXPORTS ON)
target_compile_features(calcdemo PRIVATE cxx_std_17)
target_include_directories(calcdemo SYSTEM PRIVATE "${LLVM_INCLUDE_DIR}")
target_compile_options(calcdemo PRIVATE ${LLVM_CXXFLAGS})
target_link_libraries(calcdemo PRIVATE ${LLVM_LDFLAGS})

include(CTest)
if(BUILD_TESTING)
    add_executable(matrix_det_test tests/matrix_det_test.cpp runtime.cpp)
    target_compile_features(matrix_det_test PRIVATE cxx_std_17)
    target_include_directories(matrix_det_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(matrix_det_test SYSTEM PRIVATE "${LLVM_INCLUDE_DIR}")
    target_compile_options(matrix_det_test PRIVATE ${LLVM_CXXFLAGS})
    target_link_libraries(matrix_det_test PRIVATE ${LLVM_LDFLAGS})
    add_test(NAME matrix_det COMMAND matrix_det_test)

    add_executable(matrix_ref_test tests/matrix_ref_test.cpp runtime.cpp)
    target_compile_features(matrix_ref_test PRIVATE cxx_std_17)
    target_include_directories(matrix_ref_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(matrix_ref_test SYSTEM PRIVATE "${LLVM_INCLUDE_DIR}")
    target_compile_options(matrix_ref_test PRIVATE ${LLVM_CXXFLAGS})
    target_link_libraries(matrix_ref_test PRIVATE ${LLVM_LDFLAGS})
    add_test(NAME matrix_ref COMMAND matrix_ref_test)

    add_executable(enumerable_test tests/enumerable_test.cpp)
    target_compile_features(enumerable_test PRIVATE cxx_std_17)
    target_include_directories(enumerable_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME enumerable COMMAND enumerable_test)
endif()
