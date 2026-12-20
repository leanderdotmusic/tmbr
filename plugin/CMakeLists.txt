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

# --- Two plugins from the same sources ------------------------------------------
# tmbr   = concept A (formant rotation). Codes and bundle ID must never change
#          (saved Ableton sets find the plugin by them).
# tmbr C = concept C (formant membrane), a separate plugin with its own codes,
#          so both can be loaded side by side for comparison.
# The sources pick the concept via TMBR_FLAVOR_MEMBRANE (plugin/src/Flavor.h).
function(tmbr_add_plugin target product_name plugin_name plugin_code bundle_id membrane)
    juce_add_plugin(${target}
        PRODUCT_NAME                "${product_name}"
        PLUGIN_NAME                 "${plugin_name}"
        COMPANY_NAME                "leanderdotmusic"
        BUNDLE_ID                   "${bundle_id}"
        # 4-char codes. Manufacturer: must contain an upper-case letter (Apple
        # reserves all-lowercase codes). Plugin: exactly one upper-case letter,
        # at the start (GarageBand requirement, harmless elsewhere).
        PLUGIN_MANUFACTURER_CODE    Lndr
        PLUGIN_CODE                 ${plugin_code}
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

    target_sources(${target} PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/TmbrLookAndFeel.cpp
        src/Parameters.cpp
        src/EnvelopeDisplay.cpp)

    target_include_directories(${target} PRIVATE
        src
        ${CMAKE_CURRENT_BINARY_DIR}/generated)

    target_compile_definitions(${target} PUBLIC
        TMBR_FLAVOR_MEMBRANE=${membrane}
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(${target}
        PRIVATE
            tmbr_core
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

tmbr_add_plugin(tmbr  "tmbr"  "tmbr"   Tmbr "com.leanderdotmusic.tmbr"  0)
tmbr_add_plugin(tmbrC "tmbrC" "tmbr C" Tmbc "com.leanderdotmusic.tmbrc" 1)
