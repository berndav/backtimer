pragma Singleton
import QtQuick

// Stand-in for the app's Preferences singleton (which needs the C++ types)
// in the QML test module: only what the tested files read.
QtObject {
    property bool showTooltips: true
}
