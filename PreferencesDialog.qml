import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Backtimer

// Preferences: the time-of-day colour and font for each time source, the
// timecode input and the NTP server.
// Changes apply at once and are saved by Preferences / NtpClient.
Dialog {
    id: root

    required property ShowClock clock

    // Which Preferences colour property the colour dialog is editing.
    property string editingKey

    title: qsTr("Preferences")
    modal: true
    standardButtons: Dialog.Close

    onAboutToShow: {
        serverField.text = root.clock.ntp.server
        root.clock.timecode.refreshDevices()
    }

    function chooseColor(key) {
        root.editingKey = key
        colorDialog.selectedColor = Preferences[key]
        colorDialog.open()
    }

    ColorDialog {
        id: colorDialog
        title: qsTr("Time of Day Colour")
        onAccepted: Preferences[root.editingKey] = colorDialog.selectedColor
    }

    ColumnLayout {
        spacing: 14

        Label {
            text: qsTr("TIME OF DAY")
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
            font.letterSpacing: 1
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

        Label {
            Layout.topMargin: 6
            text: qsTr("TIMECODE INPUT")
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
            font.letterSpacing: 1
        }

        TimecodeInputSettings {
            reader: root.clock.timecode
        }

        Label {
            Layout.topMargin: 6
            text: qsTr("NTP")
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
            font.letterSpacing: 1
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
    }
}
