cmake_minimum_required(VERSION 3.24)
project(MetalScaler VERSION 0.0.0 LANGUAGES CXX)

add_library(metalscaler_core STATIC
    src/version.cpp
    src/temporal.cpp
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

include(CTest)
if(BUILD_TESTING)
    function(add_metalscaler_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE MetalScaler::Core)
        # Guard tests use assert even in release builds.
        if(MSVC)
            target_compile_options(${name} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${name} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    foreach(name IN ITEMS temporal profile lifetime odyssey)
        add_metalscaler_test(core_${name} tests/${name}.cpp)
    endforeach()
    foreach(name IN ITEMS camera_feedback feedback recording swapchain_owner transition)
        add_metalscaler_test(guard_${name} tools/temporal/test_${name}.cpp)
    endforeach()
endif()
