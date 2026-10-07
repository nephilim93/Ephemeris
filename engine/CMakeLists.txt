# EPHEMERIS engine — pure C++17 static library.
# HARD RULE: no JUCE, no OS, no allocation in the process path.
# Everything here must compile for macOS *and* bare-metal/embedded targets.

add_library(ephemeris_engine STATIC
    src/PulseEngine.cpp
)

target_include_directories(ephemeris_engine PUBLIC include)

target_compile_features(ephemeris_engine PUBLIC cxx_std_17)
