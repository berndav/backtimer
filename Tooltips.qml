pragma Singleton
import QtQuick
import Backtimer

// Every hover hint's wording and look, in one place. Hint.qml shows them;
// turn them all off with Preferences > General > Show tooltips.
//
// Editing the text: change only what's inside qsTr("..."). "\n" starts a new
// line. Rebuild the app afterwards (QML files are built in).
QtObject {
    // ---- Look

    readonly property int delay: 800            // ms the mouse must rest before a hint shows
    readonly property color background: Theme.header
    readonly property color textColor: Theme.text
    readonly property int fontSize: 13          // px
    readonly property int maxWidth: 520         // px; longer lines wrap

    // ---- Time fields

    // Item length in the rundown.
    readonly property string lengthField: qsTr("Tab in or triple-click: type digits from the right (110 = 01:10; 1.30 = 01:30).\nClick: overwrite from there. Double-click: type into that part.\nUp/Down, the wheel or the arrows step the time.")

    // Show start and Show end.
    readonly property string startEndField: qsTr("Tab in or triple-click: type digits from the right (183000 = 18:30:00; 18.30. = 18:30:00).\nClick: overwrite from there. Double-click: type into that part.\nUp/Down, the wheel or the arrows step the time.")

    // ---- Rundown

    readonly property string bigTimer: qsTr("Show the large countdown while this item is on air")

    // ---- Start / Pause button (the text depends on the show's state and Shift)

    readonly property string start: qsTr("Starts the show from the selected item\nShift: Reset")
    readonly property string pause: qsTr("Holds the on-air item's time (the pad keeps following the clock)\nShift: Stop")
    readonly property string resume: qsTr("Carries on with the paused item\nShift: Reset")
    readonly property string stop: qsTr("Stops the show")
    readonly property string reset: qsTr("Stops the show and goes back to the first item")
}
