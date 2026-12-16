import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Time of day drawn in the colour and font chosen for its source in
// Preferences (where the source is also chosen). Label and digits line up on
// one side (`alignment`), with a short status (TC rate or NTP state) beside
// the label. Timecode shows frames (hh:mm:ss:ff) and turns
// red while lost or not yet locked.
ColumnLayout {
    id: root

    required property ShowClock clock
    // Qt.AlignRight: label and digits on the right, status left of the label.
    // Qt.AlignLeft: mirrored (label and digits on the left, status after it).
    property int alignment: Qt.AlignRight

    readonly property NtpClient ntp: root.clock.ntp
    readonly property TimecodeReader tc: root.clock.timecode
    readonly property bool isTimecode: root.clock.timeSource === ShowClock.Timecode
    readonly property bool tcLocked: root.tc.status === TimecodeReader.Locked
    readonly property color valueColor: root.isTimecode && !root.tcLocked
                                        ? Preferences.todTimecodeLostColor
                                        : Preferences.todColor(root.clock.timeSource)
    readonly property string valueFont: Preferences.todFont(root.clock.timeSource)
    readonly property int baseSize: 30
    // Scale each font so its digits are as tall as the System font's at
    // baseSize (the seven-segment digits are taller per pixel size).
    readonly property int valueSize: valueMetrics.tightBoundingRect.height > 0
                                     ? Math.round(root.baseSize * referenceMetrics.tightBoundingRect.height
                                                  / valueMetrics.tightBoundingRect.height)
                                     : root.baseSize

    // Every status text, to size the status label to the widest one.
    readonly property var statusTexts: [
        "30 NDF", qsTr("TC LOST"), qsTr("no TC input"),
        qsTr("%1 ms").arg("+8888"), qsTr("syncing…"), qsTr("lost"), qsTr("no reply"), qsTr("no server")
    ]
    readonly property real statusWidth: Math.ceil(Math.max(...root.statusTexts.map(t => statusMetrics.advanceWidth(t))))

    FontMetrics {
        id: statusMetrics
        font.pixelSize: 11
        font.bold: true
    }

    TextMetrics {
        id: referenceMetrics
        text: "0"
        font.family: Preferences.todFont(ShowClock.SystemClock)
        font.pixelSize: root.baseSize
        font.bold: true
    }

    // Line height and baseline of the System font: the digit row keeps this
    // height for every source, so switching source never moves the boxes.
    FontMetrics {
        id: referenceLine
        font: referenceMetrics.font
    }

    TextMetrics {
        id: valueMetrics
        text: "0"
        font.family: root.valueFont
        font.pixelSize: root.baseSize
        font.bold: true
    }

    spacing: 2

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        // The items below are in right-aligned order; mirror them for left.
        layoutDirection: root.alignment === Qt.AlignLeft ? Qt.RightToLeft : Qt.LeftToRight

        Item {
            Layout.fillWidth: true
        }

        // Fixed width (the widest status text), so a change of status or source
        // never resizes the boxes around it.
        Label {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: root.statusWidth
            // Against the label, whichever side it's on.
            horizontalAlignment: root.alignment === Qt.AlignLeft ? Text.AlignLeft : Text.AlignRight
            elide: Text.ElideRight
            font: statusMetrics.font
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

        // Right-aligned, above the right edge of the digits.
        Label {
            Layout.alignment: Qt.AlignTop
            text: qsTr("TIME OF DAY")
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
            font.letterSpacing: 1
        }
    }

    Item {
        Layout.alignment: root.alignment
        implicitWidth: valueText.implicitWidth
        implicitHeight: Math.ceil(referenceLine.height)

        // Unlit segments behind the digits, like a real LCD.
        Text {
            y: valueText.y
            visible: root.isTimecode && root.valueFont.startsWith("DSEG")
            text: "88:88:88:88"
            color: Qt.rgba(root.valueColor.r, root.valueColor.g, root.valueColor.b, 0.1)
            font: valueText.font
        }

        Text {
            id: valueText
            // On the System font's baseline, whatever the font.
            y: Math.round(referenceLine.ascent - valueText.baselineOffset)
            // Until timecode first locks, the computer clock with dashes for frames.
            text: !root.isTimecode ? root.clock.timeOfDay
                  : root.tc.text.length > 0 ? root.tc.text
                  : root.clock.timeOfDay + ":--"
            color: root.valueColor
            font.family: root.valueFont
            font.pixelSize: root.valueSize
            font.bold: true
        }
    }
}
