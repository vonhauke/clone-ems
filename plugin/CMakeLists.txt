set(MONZA_SOURCES src/PluginProcessor.cpp src/PluginProcessor.h src/MatrixEditor.cpp src/MatrixEditor.h
    src/Vcs3Panel.cpp src/Vcs3Panel.h src/AksPanel.cpp src/AksPanel.h)

function(monza_add_plugin target product code define)
  juce_add_plugin(${target}
    PRODUCT_NAME "${product}"
    COMPANY_NAME "Monza"
    BUNDLE_ID "com.monza.${target}"
    PLUGIN_MANUFACTURER_CODE Mnza
    PLUGIN_CODE ${code}
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(${target} PRIVATE ${MONZA_SOURCES})
  target_compile_definitions(${target} PUBLIC
    ${define}=1
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(${target} PRIVATE
    monza_engine
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
endfunction()

monza_add_plugin(MonzaVCS3 "Monza VCS3" MvC3 MONZA_PANEL_VCS3)
monza_add_plugin(MonzaAKS  "Monza AKS"  MaKS MONZA_PANEL_AKS)
