import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Time of day drawn in the colour and font chosen for its source in
// Preferences. The header line has the label on the left and, right-aligned
// above the digits, a short status (TC rate or NTP state) and the source
// selector (System / NTP / TC). Timecode shows frames (hh:mm:ss:ff) and turns
// red while lost or not yet locked.
ColumnLayout {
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

        // Top, so it lines up with the captions beside it in TimingBox.
        Label {
            Layout.alignment: Qt.AlignTop
            text: qsTr("TIME OF DAY")
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
            font.letterSpacing: 1
        }

        Item {
            Layout.fillWidth: true
        }

        // Fixed width (the widest status text), so a change of status or source
        // never resizes the boxes around it.
        Label {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: root.statusWidth
            horizontalAlignment: Text.AlignRight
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

        ComboBox {
            id: sourceBox
            // No keyboard focus, so Space or arrows during a show can't switch it.
            focusPolicy: Qt.NoFocus
            font.pixelSize: 12
            // Only as wide as its longest entry ("System") plus the arrow.
            implicitContentWidthPolicy: ComboBox.WidestText
            implicitWidth: sourceBox.implicitContentWidth + sourceBox.leftPadding + sourceBox.rightPadding
            textRole: "text"
            valueRole: "value"
            model: [
                { text: qsTr("System"), value: ShowClock.SystemClock },
                { text: qsTr("NTP"), value: ShowClock.Ntp },
                { text: qsTr("TC"), value: ShowClock.Timecode }
            ]
            // count makes this re-run once the model is loaded: indexOfValue()
            // alone isn't tracked, so the box could stay blank.
            currentIndex: sourceBox.count > 0 ? sourceBox.indexOfValue(root.clock.timeSource) : -1
            onActivated: root.clock.timeSource = sourceBox.currentValue

            ToolTip.visible: sourceBox.hovered && root.clock.timeSource !== ShowClock.SystemClock
            ToolTip.delay: 500
            ToolTip.text: root.isTimecode
                          ? (root.tc.inputError.length > 0 ? root.tc.inputError : qsTr("Timecode input: Edit > Preferences"))
                          : qsTr("Server: %1").arg(root.ntp.server.length > 0 ? root.ntp.server : qsTr("none"))
        }
    }

    Item {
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
