pragma Singleton
import QtQuick
import QtCore
import Backtimer

// User preferences, saved between runs. Edited in PreferencesWindow.
Settings {
    id: root

    category: "preferences"

    property color todSystemColor: Theme.todSystemDefault
    property color todNtpColor: Theme.todNtpDefault
    property color todTimecodeColor: Theme.todTimecodeDefault
    property color todTimecodeLostColor: Theme.todTimecodeLostDefault

    property string todSystemFont: Theme.monoFont
    property string todNtpFont: Theme.monoFont
    property string todTimecodeFont: Theme.segmentFont

    // Files: where Open / Save As start. Empty = Documents.
    property url defaultFolder
    property bool openInLastFolder: true

    function todColor(source) {
        switch (source) {
        case ShowClock.Ntp:
            return root.todNtpColor
        case ShowClock.Timecode:
            return root.todTimecodeColor
        default:
            return root.todSystemColor
        }
    }

    function todFont(source) {
        switch (source) {
        case ShowClock.Ntp:
            return root.todNtpFont
        case ShowClock.Timecode:
            return root.todTimecodeFont
        default:
            return root.todSystemFont
        }
    }
}
