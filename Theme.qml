pragma Singleton
import QtQuick

QtObject {
    readonly property color background: "#121417"
    readonly property color panel: "#1c1f23"
    readonly property color panelAlt: "#202429"
    readonly property color header: "#2a2f35"
    readonly property color border: "#363c44"
    readonly property color text: "#e8eaed"
    readonly property color textDim: "#8b929b"
    readonly property color selected: "#22364f"
    readonly property color editing: "#7fb3ff"
    readonly property color onAir: "#c62828"
    readonly property color onAirSoft: "#3d1a1a"
    readonly property color under: "#f2b134"
    readonly property color over: "#ff5252"
    readonly property color onTime: "#4caf50"
    readonly property color startButton: "#2e7d32"
    readonly property color stopButton: "#c62828"
    readonly property color pauseButton: "#f2b134"  // amber, dark text
    readonly property color resetButton: "#455a64"
    readonly property color fieldBase: "#15171a"     // palette Base (main.cpp): text field background

    // Default item colour rules (Preferences > Item Colours): rows whose
    // description starts with the prefix get this background and text.
    readonly property var itemColourDefaults: [
        { prefix: "EVS-SOT", background: "#90ee90", text: "#121417" },    // light green
        { prefix: "COMMERCIAL", background: "#e0ffff", text: "#121417" }  // light cyan
    ]

    // Default time-of-day colour and font for each time source. The user's
    // choices are in Preferences; these are what "Default" restores.
    readonly property color todSystemDefault: "#ffffff"
    readonly property color todNtpDefault: "#ffd600"
    readonly property color todTimecodeDefault: "#39ff14"
    readonly property color todTimecodeLostDefault: "#ff5252" // TC lost or not yet locked
    // Seven-segment LCD font, bundled (fonts/, loaded in main.cpp). Timecode only.
    readonly property string segmentFont: "DSEG7 Classic"

    readonly property string monoFont: Qt.platform.os === "windows" ? "Consolas"
                                     : Qt.platform.os === "osx" ? "Menlo"
                                     : "DejaVu Sans Mono"

    readonly property int spacing: 8
    readonly property int cellPadding: 6
    readonly property int rowHeight: 38
    // Extra right padding on time fields: clicking there (right of the last
    // digit) starts calculator-style entry. Length labels use it too so the
    // length column lines up.
    readonly property int lengthInset: 16

    // Column widths shared by the header, the rows and the on-air bar
    readonly property int colNumber: 70
    readonly property int colLength: 96
    readonly property int colBacktime: 120
    readonly property int colBig: 84
}
