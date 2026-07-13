cmake_minimum_required(VERSION 3.22)

project(PulsarMono VERSION 1.0.0)

# --- Point this at your local JUCE checkout ---
# git clone https://github.com/juce-framework/JUCE.git
add_subdirectory(JUCE)

juce_add_plugin(PulsarMono
    COMPANY_NAME                "Hitclub DSP"
    PLUGIN_MANUFACTURER_CODE    Hcdp
    PLUGIN_CODE                 Plsr
    FORMATS                     VST3 AU Standalone
    PRODUCT_NAME                "Pulsar Mono"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES             Instrument Synth
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD     TRUE
)

juce_generate_juce_header(PulsarMono)

target_sources(PulsarMono PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/GlowKnobLookAndFeel.cpp
)

target_compile_definitions(PulsarMono PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PulsarMono PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_processors
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
