cmake_minimum_required(VERSION 3.15)

project(calcdemo LANGUAGES CXX)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

file(GLOB CALCDEMO_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_executable(calcdemo ${CALCDEMO_SOURCES})
target_compile_features(calcdemo PRIVATE cxx_std_17)
