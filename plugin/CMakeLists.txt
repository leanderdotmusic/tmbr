# tmbr plugin: JUCE wrapper around the mono core.

# --- Build info shown in the UI ------------------------------------------------
# Regenerated on every configure. The build scripts always re-run configure, so
# the timestamp is the time of that build.
execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE TMBR_GIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(NOT TMBR_GIT_HASH)
    set(TMBR_GIT_HASH "nogit")
endif()
string(TIMESTAMP TMBR_BUILD_TIME "%Y-%m-%d %H:%M UTC" UTC)
configure_file(BuildInfo.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/BuildInfo.h @ONLY)

# --- Formats -------------------------------------------------------------------
# AU only exists on macOS. On Linux we still build VST3/Standalone so the code
# can be compile-checked in CI or a container.
if(APPLE)
    set(TMBR_FORMATS VST3 AU Standalone)
else()
    set(TMBR_FORMATS VST3 Standalone)
endif()

juce_add_plugin(tmbr
    PRODUCT_NAME                "tmbr"
    COMPANY_NAME                "leanderdotmusic"
    BUNDLE_ID                   "com.leanderdotmusic.tmbr"
    # 4-char codes. Manufacturer: must contain an upper-case letter (Apple
    # reserves all-lowercase codes). Plugin: exactly one upper-case letter, at
    # the start (GarageBand requirement, harmless elsewhere).
    PLUGIN_MANUFACTURER_CODE    Lndr
    PLUGIN_CODE                 Tmbr
    FORMATS                     ${TMBR_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE                kAudioUnitType_Effect   # 'aufx'
    VST3_CATEGORIES             Fx
    COPY_PLUGIN_AFTER_BUILD     FALSE  # installation is done by scripts/install.sh
    NEEDS_WEB_BROWSER           FALSE
    NEEDS_CURL                  FALSE)

target_sources(tmbr PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/TmbrLookAndFeel.cpp
    src/Parameters.cpp
    src/EnvelopeDisplay.cpp)

target_include_directories(tmbr PRIVATE
    src
    ${CMAKE_CURRENT_BINARY_DIR}/generated)

target_compile_definitions(tmbr PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(tmbr
    PRIVATE
        tmbr_core
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
