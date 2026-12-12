cmake_minimum_required(VERSION 3.21)

project(Backtimer VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appBacktimer
    src/main.cpp
)

set_source_files_properties(Theme.qml Preferences.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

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
        PreferencesDialog.qml
        ColorRow.qml
    SOURCES
        src/timeutil.h
        src/rundownmodel.h
        src/rundownmodel.cpp
        src/showclock.h
        src/showclock.cpp
        src/ntpclient.h
        src/ntpclient.cpp
        src/timecode.h
        src/timecodetracker.h
        src/timecodetracker.cpp
        src/timecodereader.h
        src/timecodereader.cpp
)

target_include_directories(appBacktimer PRIVATE src)

# Seven-segment font for timecode (DSEG7, SIL Open Font License: fonts/DSEG-LICENSE.txt)
qt_add_resources(appBacktimer "fonts"
    PREFIX "/"
    FILES fonts/DSEG7Classic-Bold.ttf
)

target_link_libraries(appBacktimer PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
)

set_target_properties(appBacktimer PROPERTIES
    OUTPUT_NAME Backtimer
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

include(GNUInstallDirs)
install(TARGETS appBacktimer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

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
endif()
