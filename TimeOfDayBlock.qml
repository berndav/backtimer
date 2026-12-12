import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Time of day with its source selector (System / NTP / TC) beside it, drawn in
// the colour and font chosen for the source in Preferences. Timecode shows
// frames (hh:mm:ss:ff) and turns red while lost or not yet locked; a short
// status line under the selector gives the TC rate or the NTP state.
RowLayout {
    id: root

    required property ShowClock clock

    readonly property NtpClient ntp: root.clock.ntp
    readonly property TimecodeReader tc: root.clock.timecode
    readonly property bool isTimecode: root.clock.timeSource === ShowClock.Timecode
    readonly property bool tcLocked: root.tc.status === TimecodeReader.Locked
    readonly property color valueColor: root.isTimecode && !root.tcLocked
                                        ? Preferences.todTimecodeLostColor
                                        : Preferences.todColor(root.clock.timeSource)
    readonly property string valueFont: Preferences.todFont(root.clock.timeSource)

    spacing: 12

    ColumnLayout {
        spacing: 2

        Label {
            text: qsTr("TIME OF DAY")
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
            font.letterSpacing: 1
        }

        Item {
            implicitWidth: valueText.implicitWidth
            implicitHeight: valueText.implicitHeight

            // Unlit segments behind the digits, like a real LCD.
            Text {
                visible: root.isTimecode && root.valueFont.startsWith("DSEG")
                text: "88:88:88:88"
                color: Qt.rgba(root.valueColor.r, root.valueColor.g, root.valueColor.b, 0.1)
                font: valueText.font
            }

            Text {
                id: valueText
                // Until timecode first locks, the computer clock with dashes for frames.
                text: !root.isTimecode ? root.clock.timeOfDay
                      : root.tc.text.length > 0 ? root.tc.text
                      : root.clock.timeOfDay + ":--"
                color: root.valueColor
                font.family: root.valueFont
                font.pixelSize: 36
                font.bold: true
            }
        }
    }

    ColumnLayout {
        Layout.alignment: Qt.AlignBottom
        spacing: 2

        ComboBox {
            id: sourceBox
            // No keyboard focus, so Space or arrows during a show can't switch it.
            focusPolicy: Qt.NoFocus
            textRole: "text"
            valueRole: "value"
            model: [
                { text: qsTr("System"), value: ShowClock.SystemClock },
                { text: qsTr("NTP"), value: ShowClock.Ntp },
                { text: qsTr("TC"), value: ShowClock.Timecode }
            ]
            currentIndex: sourceBox.indexOfValue(root.clock.timeSource)
            onActivated: root.clock.timeSource = sourceBox.currentValue

            ToolTip.visible: sourceBox.hovered && root.clock.timeSource === ShowClock.Ntp
            ToolTip.delay: 500
            ToolTip.text: qsTr("Server: %1").arg(root.ntp.server.length > 0 ? root.ntp.server : qsTr("none"))
        }

        Label {
            Layout.preferredWidth: sourceBox.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 11
            font.bold: root.isTimecode
            color: {
                if (root.isTimecode)
                    return root.tcLocked ? Theme.textDim : Preferences.todTimecodeLostColor
                return root.clock.timeSource === ShowClock.Ntp
                       && root.ntp.status !== NtpClient.Synced ? Theme.under : Theme.textDim
            }
            text: {
                if (root.isTimecode) {
                    switch (root.tc.status) {
                    case TimecodeReader.Locked:
                        return root.tc.rateText
                    case TimecodeReader.Freewheel:
                        return qsTr("TC LOST")
                    default:
                        return qsTr("no TC input")
                    }
                }
                if (root.clock.timeSource !== ShowClock.Ntp)
                    return " "
                switch (root.ntp.status) {
                case NtpClient.Synced:
                    return qsTr("%1 ms").arg(root.ntp.offsetMs > 0 ? "+" + root.ntp.offsetMs : root.ntp.offsetMs)
                case NtpClient.Syncing:
                    return qsTr("syncing…")
                case NtpClient.Lost:
                    return qsTr("lost")
                case NtpClient.Failed:
                    return qsTr("no reply")
                default:
                    return qsTr("no server")
                }
            }
        }
    }
}
