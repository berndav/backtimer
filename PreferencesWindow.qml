import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Backtimer

// Edit > Preferences…: a non-modal window that can be moved aside while the
// show runs. A list of sections on the left (add new ones to `sections` and
// the StackLayout in the same order), the chosen section on the right.
// Changes apply at once and are saved by Preferences / ShowClock / NtpClient /
// TimecodeReader.
ApplicationWindow {
    id: root

    required property ShowClock clock

    // Which Preferences colour property the colour dialog is editing.
    property string editingKey

    // Listed once (it's slow) and shared by the font lists in Appearance.
    readonly property var fontFamilies: Qt.fontFamilies()

    readonly property var sections: [qsTr("General"), qsTr("Time Source"), qsTr("Appearance"), qsTr("Item Colours"), qsTr("Files")]

    // Item colour rule being edited by the colour dialog (-1: none) and which
    // of its colours ("background" or "text").
    property int editingRule: -1
    property string editingRuleColour

    title: qsTr("Preferences")
    color: Theme.background
    flags: Qt.Dialog
    width: Math.max(720, sidebar.width + pages.implicitWidth + 64)
    height: Math.max(420, pages.implicitHeight + 64)
    minimumWidth: 480
    minimumHeight: 320

    onClosing: SessionLog.action(qsTr("Preferences closed"))

    function showPreferences() {
        SessionLog.action(qsTr("Preferences opened"))
        serverField.text = root.clock.ntp.server
        root.clock.timecode.refreshDevices()
        root.show()
        root.raise()
        root.requestActivate()
    }

    function chooseColor(key) {
        root.editingRule = -1
        root.editingKey = key
        colorDialog.selectedColor = Preferences[key]
        colorDialog.open()
    }

    function chooseRuleColor(index, which) {
        root.editingRule = index
        root.editingRuleColour = which
        colorDialog.selectedColor = Preferences.itemColourList[index][which]
        colorDialog.open()
    }

    // Changes one field of item colour rule `index`.
    function setRule(index, field, value) {
        const list = Preferences.itemColourList.slice()
        list[index] = Object.assign({}, list[index], { [field]: value })
        Preferences.setItemColourRules(list)
    }

    // A local path for display ("file:///Users/x/Shows" → "/Users/x/Shows").
    function displayPath(folderUrl) {
        const s = folderUrl.toString()
        return s.startsWith("file://") ? decodeURIComponent(s.substring(7)) : s
    }

    Shortcut {
        sequences: [StandardKey.Cancel, StandardKey.Close]
        onActivated: root.close()
    }

    ColorDialog {
        id: colorDialog
        title: root.editingRule < 0 ? qsTr("Time of Day Colour")
               : root.editingRuleColour === "text" ? qsTr("Item Text Colour") : qsTr("Item Background Colour")
        onAccepted: {
            if (root.editingRule >= 0)
                root.setRule(root.editingRule, root.editingRuleColour, colorDialog.selectedColor.toString())
            else
                Preferences[root.editingKey] = colorDialog.selectedColor
        }
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Default Folder")
        currentFolder: Preferences.defaultFolder.toString().length > 0
                       ? Preferences.defaultFolder
                       : StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: Preferences.defaultFolder = folderDialog.selectedFolder
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: 160
            color: Theme.panel

            ListView {
                id: sectionList
                anchors.fill: parent
                anchors.topMargin: 12
                model: root.sections
                currentIndex: 0
                delegate: ItemDelegate {
                    required property string modelData
                    required property int index
                    width: ListView.view.width
                    text: modelData
                    highlighted: ListView.isCurrentItem
                    onClicked: sectionList.currentIndex = index
                }
            }
        }

        StackLayout {
            id: pages
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 24
            currentIndex: sectionList.currentIndex

            // General: settings that don't belong to one part of the window.
            ColumnLayout {
                spacing: 14

                Caption {
                    text: qsTr("GENERAL")
                }

                RowLayout {
                    spacing: 12

                    Label {
                        text: qsTr("Style")
                    }

                    ComboBox {
                        id: styleBox
                        Layout.preferredWidth: 200
                        model: AppStyle.styles
                        currentIndex: styleBox.count > 0 ? styleBox.find(AppStyle.chosen) : -1
                        onActivated: AppStyle.chosen = styleBox.currentText
                    }

                    Button {
                        text: qsTr("Restart Now")
                        visible: AppStyle.restartNeeded
                        // Never mid-show.
                        enabled: !root.clock.running
                        onClicked: AppStyle.requestRestart()
                    }
                }

                Label {
                    Layout.maximumWidth: 520
                    wrapMode: Text.Wrap
                    color: AppStyle.restartNeeded ? Theme.under : Theme.textDim
                    // Only Fusion and Basic follow the app's colours; the others
                    // bring their own (buttons lose their green / red / amber).
                    readonly property string caveat: ["Fusion", "Basic"].includes(AppStyle.chosen) ? ""
                        : qsTr("\nNot adapted to Backtimer yet: some colours (transport buttons, fields, item colours) may be wrong or hard to read.")
                    text: (!AppStyle.restartNeeded
                           ? qsTr("The look of buttons, lists and fields. Fusion is the default; Backtimer was designed with it.")
                           : root.clock.running
                             ? qsTr("%1 is used from the next start. Stop the show to restart now.").arg(AppStyle.chosen)
                             : qsTr("%1 is used from the next start, or restart now (you'll be asked to save any changes).").arg(AppStyle.chosen))
                          + caveat
                }

                CheckBox {
                    text: qsTr("Show tooltips")
                    checked: Preferences.showTooltips
                    onToggled: Preferences.showTooltips = checked
                }

                Label {
                    Layout.maximumWidth: 520
                    wrapMode: Text.Wrap
                    color: Theme.textDim
                    text: qsTr("Hints shown when the mouse rests on a time field or button. They are never shown over a field you are typing in.")
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            // Time Source: where the time of day comes from, and the settings
            // for the NTP and timecode sources.
            ColumnLayout {
                spacing: 14

                Caption {
                    text: qsTr("TIME OF DAY SOURCE")
                }

                RowLayout {
                    spacing: 12

                    Label {
                        text: qsTr("Source")
                    }

                    ComboBox {
                        id: sourceBox
                        Layout.preferredWidth: 200
                        textRole: "text"
                        valueRole: "value"
                        model: [
                            { text: qsTr("System clock"), value: ShowClock.SystemClock },
                            { text: qsTr("NTP"), value: ShowClock.Ntp },
                            { text: qsTr("Timecode"), value: ShowClock.Timecode }
                        ]
                        // count makes this re-run once the model is loaded: indexOfValue()
                        // alone isn't tracked, so the box could stay blank.
                        currentIndex: sourceBox.count > 0 ? sourceBox.indexOfValue(root.clock.timeSource) : -1
                        onActivated: root.clock.timeSource = sourceBox.currentValue
                    }
                }

                Caption {
                    Layout.topMargin: 6
                    text: qsTr("TIMECODE INPUT")
                }

                TimecodeInputSettings {
                    reader: root.clock.timecode
                }

                Caption {
                    Layout.topMargin: 6
                    text: qsTr("NTP")
                }

                RowLayout {
                    spacing: 12

                    Label {
                        text: qsTr("Server")
                    }

                    TextField {
                        id: serverField
                        Layout.preferredWidth: 260
                        placeholderText: qsTr("e.g. pool.ntp.org")
                        onEditingFinished: root.clock.ntp.server = serverField.text
                    }
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            // Appearance: time-of-day colour and font for each source.
            ColumnLayout {
                spacing: 14

                Caption {
                    text: qsTr("TIME OF DAY")
                }

                ColumnLayout {
                    spacing: 8

                    Repeater {
                        model: [
                            { name: qsTr("System clock"), sample: "18:00:00",
                              colorKey: "todSystemColor", colorDefault: Theme.todSystemDefault,
                              fontKey: "todSystemFont", fontDefault: Theme.monoFont },
                            { name: qsTr("NTP"), sample: "18:00:00",
                              colorKey: "todNtpColor", colorDefault: Theme.todNtpDefault,
                              fontKey: "todNtpFont", fontDefault: Theme.monoFont },
                            { name: qsTr("Timecode"), sample: "18:00:00:12",
                              colorKey: "todTimecodeColor", colorDefault: Theme.todTimecodeDefault,
                              fontKey: "todTimecodeFont", fontDefault: Theme.segmentFont },
                            { name: qsTr("Timecode lost"), sample: "18:00:00:12",
                              colorKey: "todTimecodeLostColor", colorDefault: Theme.todTimecodeLostDefault,
                              fontKey: "todTimecodeFont", fontDefault: "" }
                        ]

                        delegate: ColorRow {
                            required property var modelData
                            name: modelData.name
                            sampleText: modelData.sample
                            fontFamilies: root.fontFamilies
                            swatch: Preferences[modelData.colorKey]
                            fontFamily: Preferences[modelData.fontKey]
                            // "Timecode lost" uses the timecode font; only its colour is separate.
                            showFont: modelData.fontDefault.length > 0
                            onChooseRequested: root.chooseColor(modelData.colorKey)
                            onFontChosen: family => Preferences[modelData.fontKey] = family
                            onResetRequested: {
                                Preferences[modelData.colorKey] = modelData.colorDefault
                                if (modelData.fontDefault.length > 0)
                                    Preferences[modelData.fontKey] = modelData.fontDefault
                            }
                        }
                    }
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            // Item Colours: rundown rows coloured by how their description starts.
            ColumnLayout {
                spacing: 14

                Caption {
                    text: qsTr("ITEM COLOURS")
                }

                Label {
                    Layout.maximumWidth: 560
                    wrapMode: Text.Wrap
                    color: Theme.textDim
                    text: qsTr("Rundown items whose description starts with one of these (upper or lower case) get its background and text colours. If several match, the first one in the list wins.")
                }

                // One row per rule; fixed widths keep the columns lined up.
                ColumnLayout {
                    spacing: 8

                    RowLayout {
                        spacing: 12

                        Label {
                            Layout.preferredWidth: 180
                            text: qsTr("Starts with")
                            color: Theme.textDim
                        }
                        Label {
                            text: qsTr("Looks like")
                            color: Theme.textDim
                        }
                    }

                    Repeater {
                        model: Preferences.itemColourList

                        delegate: RowLayout {
                            id: ruleRow
                            required property var modelData
                            required property int index
                            spacing: 12

                            TextField {
                                id: prefixField
                                Layout.preferredWidth: 180
                                text: ruleRow.modelData.prefix
                                placeholderText: qsTr("e.g. EVS-SOT")
                                onEditingFinished: {
                                    if (prefixField.text !== ruleRow.modelData.prefix)
                                        root.setRule(ruleRow.index, "prefix", prefixField.text)
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 240
                                Layout.preferredHeight: prefixField.implicitHeight
                                color: ruleRow.modelData.background
                                radius: 3

                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    x: 8
                                    width: parent.width - 16
                                    elide: Text.ElideRight
                                    text: (ruleRow.modelData.prefix || "") + qsTr(" sample item")
                                    color: ruleRow.modelData.text
                                }
                            }

                            Button {
                                text: qsTr("Background…")
                                onClicked: root.chooseRuleColor(ruleRow.index, "background")
                            }

                            Button {
                                text: qsTr("Text…")
                                onClicked: root.chooseRuleColor(ruleRow.index, "text")
                            }

                            Button {
                                text: qsTr("Remove")
                                onClicked: {
                                    const list = Preferences.itemColourList.slice()
                                    list.splice(ruleRow.index, 1)
                                    Preferences.setItemColourRules(list)
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    spacing: 12

                    Button {
                        text: qsTr("Add")
                        onClicked: Preferences.setItemColourRules(Preferences.itemColourList.concat(
                                       [{ prefix: "", background: Theme.itemColourDefaults[0].background,
                                          text: Theme.itemColourDefaults[0].text }]))
                    }

                    Button {
                        text: qsTr("Defaults")
                        onClicked: Preferences.setItemColourRules(Theme.itemColourDefaults)
                    }
                }

                Item {
                    Layout.fillHeight: true
                }
            }

            // Files: where the Open and Save As dialogs start.
            ColumnLayout {
                spacing: 14

                Caption {
                    text: qsTr("OPEN AND SAVE")
                }

                RowLayout {
                    spacing: 12

                    Label {
                        text: qsTr("Default folder")
                    }

                    TextField {
                        Layout.preferredWidth: 320
                        readOnly: true
                        text: Preferences.defaultFolder.toString().length > 0
                              ? root.displayPath(Preferences.defaultFolder)
                              : qsTr("Documents")
                    }

                    Button {
                        text: qsTr("Choose…")
                        onClicked: folderDialog.open()
                    }

                    Button {
                        text: qsTr("Default")
                        enabled: Preferences.defaultFolder.toString().length > 0
                        onClicked: Preferences.defaultFolder = ""
                    }
                }

                FolderDialog {
                    id: logFolderDialog
                    title: qsTr("Session Log Folder")
                    currentFolder: "file://" + SessionLog.effectiveFolder
                    onAccepted: SessionLog.folder = root.displayPath(logFolderDialog.selectedFolder)
                }

                CheckBox {
                    text: qsTr("Open in last used folder")
                    checked: Preferences.openInLastFolder
                    onToggled: Preferences.openInLastFolder = checked
                }

                Label {
                    Layout.maximumWidth: 520
                    wrapMode: Text.Wrap
                    color: Theme.textDim
                    text: Preferences.openInLastFolder
                          ? qsTr("Open and Save As start in the folder last used, or the default folder until a file has been opened or saved.")
                          : qsTr("Open and Save As always start in the default folder.")
                }

                Caption {
                    Layout.topMargin: 6
                    text: qsTr("SESSION LOG")
                }

                RowLayout {
                    spacing: 12

                    Label {
                        text: qsTr("Log folder")
                    }

                    TextField {
                        Layout.preferredWidth: 320
                        readOnly: true
                        text: SessionLog.effectiveFolder
                    }

                    Button {
                        text: qsTr("Choose…")
                        onClicked: logFolderDialog.open()
                    }

                    Button {
                        text: qsTr("Default")
                        enabled: SessionLog.folder.length > 0
                        onClicked: SessionLog.folder = ""
                    }

                    Button {
                        text: qsTr("Show")
                        onClicked: Qt.openUrlExternally("file://" + SessionLog.effectiveFolder)
                    }
                }

                Label {
                    Layout.maximumWidth: 560
                    wrapMode: Text.Wrap
                    color: SessionLog.lastError.length > 0 ? Theme.over : Theme.textDim
                    text: SessionLog.lastError.length > 0
                          ? SessionLog.lastError
                          : qsTr("A new log file is written for each session, recording everything you do from start-up to quit, plus clock and timecode events. A new folder takes effect at once. Old logs are kept.\nThis session: %1")
                            .arg(SessionLog.filePath.length > 0 ? SessionLog.filePath : qsTr("not logging to a file"))
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }
    }
}
