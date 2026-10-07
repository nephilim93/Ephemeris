# EPHEMERIS plugin — JUCE wrapper around the portable engine.

juce_add_plugin(Ephemeris
    COMPANY_NAME "JoseMa"
    BUNDLE_ID "com.josema.ephemeris"

    IS_MIDI_EFFECT TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_SYNTH FALSE

    PLUGIN_MANUFACTURER_CODE Jsma
    PLUGIN_CODE Ephm

    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Ephemeris"

    COPY_PLUGIN_AFTER_BUILD TRUE
)

target_sources(Ephemeris PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/EphemerisLookAndFeel.cpp
    Source/OrbitView.cpp
)

target_compile_features(Ephemeris PRIVATE cxx_std_17)

target_compile_definitions(Ephemeris PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Ephemeris
    PRIVATE
        ephemeris_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
