cmake_minimum_required(VERSION 3.22)

project(EPHEMERIS VERSION 0.1.0)

# JUCE lives as a git submodule at ./JUCE (see setup.sh)
add_subdirectory(JUCE)

juce_add_plugin(Ephemeris
    COMPANY_NAME "JoseMa"
    BUNDLE_ID "com.josema.ephemeris"

    # --- MIDI FX configuration (critical for Logic's MIDI FX slot) ---
    IS_MIDI_EFFECT TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_SYNTH FALSE

    # 4-char codes: manufacturer + plugin (must be unique-ish; one uppercase min.)
    PLUGIN_MANUFACTURER_CODE Jsma
    PLUGIN_CODE Ephm

    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Ephemeris"

    COPY_PLUGIN_AFTER_BUILD TRUE   # auto-installs AU/VST3 to ~/Library/Audio/Plug-Ins
)

target_sources(Ephemeris PRIVATE
    Source/PluginProcessor.cpp
)

target_compile_features(Ephemeris PRIVATE cxx_std_17)

target_compile_definitions(Ephemeris PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Ephemeris
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
