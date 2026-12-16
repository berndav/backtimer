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

    readonly property var sections: [qsTr("Time Source"), qsTr("Appearance"), qsTr("Files")]

    title: qsTr("Preferences")
    color: Theme.background
    flags: Qt.Dialog
    width: Math.max(720, sidebar.width + pages.implicitWidth + 64)
    height: Math.max(420, pages.implicitHeight + 64)
    minimumWidth: 480
    minimumHeight: 320

    function showPreferences() {
        serverField.text = root.clock.ntp.server
        root.clock.timecode.refreshDevices()
        root.show()
        root.raise()
        root.requestActivate()
    }

    function chooseColor(key) {
        root.editingKey = key
        colorDialog.selectedColor = Preferences[key]
        colorDialog.open()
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
        title: qsTr("Time of Day Colour")
        onAccepted: Preferences[root.editingKey] = colorDialog.selectedColor
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Default Folder")
        currentFolder: Preferences.defaultFolder.toString().length > 0
                       ? Preferences.defaultFolder
                       : StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: Preferences.defaultFolder = folderDialog.selectedFolder
    }

    component SectionLabel: Label {
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 1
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

            // Time Source: where the time of day comes from, and the settings
            // for the NTP and timecode sources.
            ColumnLayout {
                spacing: 14

                SectionLabel {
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

                SectionLabel {
                    Layout.topMargin: 6
                    text: qsTr("TIMECODE INPUT")
                }

                TimecodeInputSettings {
                    reader: root.clock.timecode
                }

                SectionLabel {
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

                SectionLabel {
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

            // Files: where the Open and Save As dialogs start.
            ColumnLayout {
                spacing: 14

                SectionLabel {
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

                Item {
                    Layout.fillHeight: true
                }
            }
        }
    }
}
