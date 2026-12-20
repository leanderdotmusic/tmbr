# tmbr_core: pure DSP library. C++17 + standard library only.
# No JUCE, no exceptions, no RTTI – so the same code builds for the Daisy Seed.

add_library(tmbr_core STATIC
    src/SpectralEngine.cpp
    src/Engine.cpp
    src/RealFft.cpp
    src/CepstralEnvelope.cpp
    src/FormantRing.cpp
    src/FormantMembrane.cpp
    src/MembraneEngine.cpp)

target_include_directories(tmbr_core PUBLIC include)
target_compile_features(tmbr_core PUBLIC cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    # PRIVATE: these flags apply to the core's own sources only. JUCE code that
    # links the core may keep exceptions/RTTI.
    target_compile_options(tmbr_core PRIVATE
        -fno-exceptions -fno-rtti
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion)
endif()

# Position independent: the static core is linked into plugin bundles (shared objects).
set_target_properties(tmbr_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
