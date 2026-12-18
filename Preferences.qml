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

    // General: hover tooltips on fields and buttons.
    property bool showTooltips: true

    // Item colours: JSON list of { prefix, background, text }, first match
    // wins. Edited through setItemColourRules().
    property string itemColourRules: JSON.stringify(Theme.itemColourDefaults)

    readonly property var itemColourList: {
        try {
            const list = JSON.parse(root.itemColourRules)
            return Array.isArray(list) ? list : []
        } catch (e) {
            return []
        }
    }

    function setItemColourRules(list) {
        root.itemColourRules = JSON.stringify(list)
    }

    // The first rule whose prefix the description starts with (ignoring case
    // and leading spaces), or null.
    function itemColourFor(description) {
        const d = description.replace(/^\s+/, "").toUpperCase()
        for (const rule of root.itemColourList) {
            const prefix = (rule.prefix || "").trim().toUpperCase()
            if (prefix.length > 0 && d.startsWith(prefix))
                return rule
        }
        return null
    }

    // ---- Session log: every change the user makes here is recorded.
    // Not while the saved values load at start-up (they also fire the
    // change handlers); `loaded` turns on just after.
    property bool loaded: false
    Component.onCompleted: Qt.callLater(() => root.loaded = true)

    function logChange(what, value) {
        if (root.loaded)
            SessionLog.action(qsTr("Preference: %1 -> %2").arg(what).arg(value))
    }

    onTodSystemColorChanged: logChange("time of day colour (system clock)", todSystemColor)
    onTodNtpColorChanged: logChange("time of day colour (NTP)", todNtpColor)
    onTodTimecodeColorChanged: logChange("time of day colour (timecode)", todTimecodeColor)
    onTodTimecodeLostColorChanged: logChange("time of day colour (timecode lost)", todTimecodeLostColor)
    onTodSystemFontChanged: logChange("time of day font (system clock)", todSystemFont)
    onTodNtpFontChanged: logChange("time of day font (NTP)", todNtpFont)
    onTodTimecodeFontChanged: logChange("time of day font (timecode)", todTimecodeFont)
    onShowTooltipsChanged: logChange("show tooltips", showTooltips ? "on" : "off")
    onItemColourRulesChanged: logChange("item colours", itemColourRules)
    onDefaultFolderChanged: logChange("default folder", defaultFolder.toString().length > 0 ? defaultFolder : "Documents/Backtimer")
    onOpenInLastFolderChanged: logChange("open in last used folder", openInLastFolder ? "on" : "off")

    // ~/Documents/Backtimer (created by main() at start-up; src/appfolder.h).
    readonly property url appFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation) + "/Backtimer"

    // Files: where Open / Save As start. Empty = appFolder.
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
