# src/core/CMakeLists.txt

add_library(dsp_core OBJECT
    fft/fft.cpp
    filters/filter.cpp
    modulation/modulator.cpp
    pll/pll.cpp
)

target_include_directories(dsp_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src
)

# Add compiler flags specific to DSP core
target_compile_options(dsp_core
    PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/arch:AVX2>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-mavx2>
)