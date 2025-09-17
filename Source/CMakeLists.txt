set(TARGET_NAME MTC_Router)

set(SRC
    Main.cpp
    MainComponent.h
    MainComponent.cpp

    utils/Config.h
    utils/Config.cpp
    utils/Logger.h
    utils/EventQueues.h
    utils/Timecode.h
    utils/Timecode.cpp

    midi/MidiPorts.h
    midi/MidiPorts.cpp
    midi/MtcParser.h
    midi/MtcParser.cpp
    midi/Mmc.h
    midi/Mmc.cpp

    router/Smoother.h
    router/Smoother.cpp
    router/RouterStateMachine.h
    router/RouterStateMachine.cpp
)

juce_add_gui_app(${TARGET_NAME}
    PRODUCT_NAME "MTC Router"
    VERSION "1.0.0"
    COMPANY_NAME ""
    BUNDLE_ID com.example.mtcrouter
)

target_sources(${TARGET_NAME} PRIVATE ${SRC})

target_compile_definitions(${TARGET_NAME}
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_APPLICATION_NAME_STRING="MTC Router"
        JUCE_APPLICATION_VERSION_STRING="1.0.0"
)

target_link_libraries(${TARGET_NAME}
    PRIVATE
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_audio_basics
        juce::juce_audio_devices
)
