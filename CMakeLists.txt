cmake_minimum_required(VERSION 3.24)
project(MetalScaler VERSION 0.0.0 LANGUAGES CXX)

# Research scaffold only; no graphics processing is implemented yet.
add_library(metalscaler_core STATIC
    src/version.cpp
)
add_library(MetalScaler::Core ALIAS metalscaler_core)

target_compile_features(metalscaler_core PUBLIC cxx_std_20)
target_include_directories(metalscaler_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

set_target_properties(metalscaler_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
