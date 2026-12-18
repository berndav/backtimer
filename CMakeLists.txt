cmake_minimum_required(VERSION 3.21)

project(Backtimer VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network Multimedia)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appBacktimer
    src/main.cpp
)

set_source_files_properties(Theme.qml Preferences.qml Tooltips.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appBacktimer
    URI Backtimer
    VERSION 1.0
    QML_FILES
        Main.qml
        Theme.qml
        AppMenuBar.qml
        FileActions.qml
        TimingBox.qml
        InfoBlock.qml
        TimeField.qml
        CellField.qml
        DigitEntryField.qml
        BigTimerPanel.qml
        PadDisplay.qml
        CurrentItemBar.qml
        RundownView.qml
        RundownHeader.qml
        HeaderLabel.qml
        RundownDelegate.qml
        TransportBar.qml
        Preferences.qml
        TimeOfDayBlock.qml
        PreferencesWindow.qml
        ColorRow.qml
        TimecodeInputSettings.qml
        HelpWindow.qml
        Hint.qml
        Caption.qml
        Tooltips.qml
    SOURCES
        src/helptext.h
        src/helptext.cpp
        src/timeutil.h
        src/rundownmodel.h
        src/rundownmodel.cpp
        src/showclock.h
        src/showclock.cpp
        src/keystate.h
        src/keystate.cpp
        src/sessionlog.h
        src/sessionlog.cpp
        src/appfolder.h
        src/openrequests.h
        src/openrequests.cpp
        src/ntpclient.h
        src/ntpclient.cpp
        src/timecode.h
        src/timecodetracker.h
        src/timecodetracker.cpp
        src/timecodereader.h
        src/timecodereader.cpp
        src/timecodeinput.h
        src/timecodeinputs.h
        src/timecodeinputs.cpp
        src/ltcdecoder.h
        src/ltcdecoder.cpp
        src/audioltcinput.h
        src/audioltcinput.cpp
        src/mtcparser.h
        src/mtcparser.cpp
)

target_include_directories(appBacktimer PRIVATE src)

# Seven-segment font for timecode (DSEG7, SIL Open Font License: fonts/DSEG-LICENSE.txt)
qt_add_resources(appBacktimer "fonts"
    PREFIX "/"
    FILES fonts/DSEG7Classic-Bold.ttf
)

# Example rundown, copied into ~/Documents/Backtimer the first time (src/appfolder.h)
qt_add_resources(appBacktimer "examples"
    PREFIX "/"
    FILES examples/Example.rundown
)

# User help shown by Help > Backtimer Help
qt_add_resources(appBacktimer "help"
    PREFIX "/"
    FILES help/help.md
)

target_compile_definitions(appBacktimer PRIVATE BACKTIMER_VERSION="${PROJECT_VERSION}")

target_link_libraries(appBacktimer PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Multimedia
)

# MIDI timecode input (CoreMIDI, macOS only for now)
if(APPLE)
    # App and .rundown document icons (icons/*.svg masters; icons/make_icns.sh
    # regenerates the .icns files).
    set(BACKTIMER_ICONS "${CMAKE_CURRENT_SOURCE_DIR}/icons/Backtimer.icns"
                        "${CMAKE_CURRENT_SOURCE_DIR}/icons/Rundown.icns")
    target_sources(appBacktimer PRIVATE ${BACKTIMER_ICONS})
    set_source_files_properties(${BACKTIMER_ICONS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    # Drop unreferenced code (mostly from the statically linked AJA library).
    target_link_options(appBacktimer PRIVATE "-Wl,-dead_strip")
    target_sources(appBacktimer PRIVATE src/midimtcinput.h src/midimtcinput.cpp)
    target_link_libraries(appBacktimer PRIVATE "-framework CoreMIDI" "-framework CoreFoundation")
endif()

# Blackmagic DeckLink input: point DECKLINK_SDK_DIR at the SDK's include folder
# for this platform (e.g. ".../Blackmagic DeckLink SDK 14.4/Mac/include").
set(DECKLINK_SDK_DIR "" CACHE PATH "DeckLink SDK include folder (empty = build without DeckLink)")
if(DECKLINK_SDK_DIR AND EXISTS "${DECKLINK_SDK_DIR}/DeckLinkAPI.h")
    message(STATUS "DeckLink input: ${DECKLINK_SDK_DIR}")
    target_sources(appBacktimer PRIVATE
        src/decklinkinput.h
        src/decklinkinput.cpp
        "${DECKLINK_SDK_DIR}/DeckLinkAPIDispatch.cpp"
    )
    target_include_directories(appBacktimer PRIVATE "${DECKLINK_SDK_DIR}")
    target_compile_definitions(appBacktimer PRIVATE BACKTIMER_HAVE_DECKLINK)
    if(APPLE)
        target_link_libraries(appBacktimer PRIVATE "-framework CoreFoundation")
    endif()
else()
    message(STATUS "DeckLink input: off (set DECKLINK_SDK_DIR to enable)")
endif()

# AJA input: point AJA_SDK_DIR at the NTV2 SDK folder (see cmake/aja.cmake).
include(cmake/aja.cmake)
if(BACKTIMER_HAVE_AJA)
    target_sources(appBacktimer PRIVATE src/ajainput.h src/ajainput.cpp)
    target_link_libraries(appBacktimer PRIVATE ajantv2)
    target_compile_definitions(appBacktimer PRIVATE BACKTIMER_HAVE_AJA)
endif()

set_target_properties(appBacktimer PROPERTIES
    OUTPUT_NAME Backtimer
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
    MACOSX_BUNDLE_GUI_IDENTIFIER com.backtimer.Backtimer
    MACOSX_BUNDLE_BUNDLE_NAME Backtimer
    MACOSX_BUNDLE_ICON_FILE Backtimer.icns
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
)

include(GNUInstallDirs)
install(TARGETS appBacktimer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Distributable app (macOS): cmake --build <dir> --target deploy
# -> <dir>/deploy/Backtimer.app, self-contained and trimmed (cmake/deploy_macos.py).
if(APPLE)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_FOUND)
        add_custom_target(deploy
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/cmake/deploy_macos.py"
                "$<TARGET_BUNDLE_DIR:appBacktimer>" "${CMAKE_BINARY_DIR}/deploy"
                "${CMAKE_SOURCE_DIR}" "${QT6_INSTALL_PREFIX}"
            DEPENDS appBacktimer
            COMMENT "Deploying a trimmed Backtimer.app to ${CMAKE_BINARY_DIR}/deploy"
            VERBATIM)
    endif()
endif()

# Unit tests: cmake --build <dir> --target tst_timecode && ctest --test-dir <dir>
find_package(Qt6 6.5 COMPONENTS Test)
if(Qt6Test_FOUND)
    enable_testing()
    qt_add_executable(tst_timecode
        tests/tst_timecode.cpp
        src/timecodetracker.cpp
    )
    target_include_directories(tst_timecode PRIVATE src)
    target_link_libraries(tst_timecode PRIVATE Qt6::Test)
    set_target_properties(tst_timecode PROPERTIES MACOSX_BUNDLE FALSE)
    add_test(NAME tst_timecode COMMAND tst_timecode)

    qt_add_executable(tst_tcinputs
        tests/tst_tcinputs.cpp
        src/ltcdecoder.cpp
        src/mtcparser.cpp
    )
    target_include_directories(tst_tcinputs PRIVATE src)
    target_link_libraries(tst_tcinputs PRIVATE Qt6::Test)
    set_target_properties(tst_tcinputs PROPERTIES MACOSX_BUNDLE FALSE)
    add_test(NAME tst_tcinputs COMMAND tst_tcinputs)

    qt_add_executable(tst_sessionlog
        tests/tst_sessionlog.cpp
        src/sessionlog.cpp
    )
    target_include_directories(tst_sessionlog PRIVATE src)
    target_link_libraries(tst_sessionlog PRIVATE Qt6::Test Qt6::Qml)
    set_target_properties(tst_sessionlog PROPERTIES MACOSX_BUNDLE FALSE)
    add_test(NAME tst_sessionlog COMMAND tst_sessionlog)

    qt_add_executable(tst_appfolder tests/tst_appfolder.cpp)
    target_include_directories(tst_appfolder PRIVATE src)
    target_link_libraries(tst_appfolder PRIVATE Qt6::Test)
    set_target_properties(tst_appfolder PROPERTIES MACOSX_BUNDLE FALSE)
    add_test(NAME tst_appfolder COMMAND tst_appfolder)

    qt_add_executable(tst_rundownfile
        tests/tst_rundownfile.cpp
        src/rundownmodel.cpp
        src/sessionlog.cpp
    )
    target_include_directories(tst_rundownfile PRIVATE src)
    target_link_libraries(tst_rundownfile PRIVATE Qt6::Test Qt6::Qml)
    set_target_properties(tst_rundownfile PROPERTIES MACOSX_BUNDLE FALSE)
    add_test(NAME tst_rundownfile COMMAND tst_rundownfile)

    # QML tests (tests/qml) need only the QML-only files they use, so they
    # run on a small Backtimer module copied into the build dir before each run.
    find_program(QMLTESTRUNNER qmltestrunner HINTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}")
    if(QMLTESTRUNNER)
        set(QMLTEST_MODULE "${CMAKE_BINARY_DIR}/qmltest/Backtimer")
        file(WRITE "${QMLTEST_MODULE}/qmldir"
            "module Backtimer\nsingleton Theme 1.0 Theme.qml\nsingleton Preferences 1.0 Preferences.qml\nDigitEntryField 1.0 DigitEntryField.qml\nHint 1.0 Hint.qml\nsingleton Tooltips 1.0 Tooltips.qml\n")
        # Preferences.qml is a stand-in from tests/qml (the real one needs the C++ types).
        add_test(NAME qmltest_module_copy COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/Theme.qml" "${CMAKE_SOURCE_DIR}/DigitEntryField.qml" "${CMAKE_SOURCE_DIR}/Hint.qml" "${CMAKE_SOURCE_DIR}/Tooltips.qml"
            "${CMAKE_SOURCE_DIR}/tests/qml/Preferences.qml" "${QMLTEST_MODULE}")
        set_tests_properties(qmltest_module_copy PROPERTIES FIXTURES_SETUP qmltest_module)
        add_test(NAME tst_digitentryfield COMMAND ${QMLTESTRUNNER}
            -import "${CMAKE_BINARY_DIR}/qmltest"
            -input "${CMAKE_SOURCE_DIR}/tests/qml/tst_digitentryfield.qml")
        set_tests_properties(tst_digitentryfield PROPERTIES FIXTURES_REQUIRED qmltest_module)
    endif()
endif()
