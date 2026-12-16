import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// The on-air item, laid out on the same columns as the rundown below.
Rectangle {
    id: root

    required property ShowClock clock

    readonly property bool live: clock.running
    readonly property color remainingColor: clock.overrun ? Theme.over
                                          : clock.remainingSeconds <= 10 ? Theme.under
                                          : Theme.text

    implicitHeight: 54
    radius: 4
    color: live ? Theme.onAirSoft : Theme.panel
    border.color: live ? Theme.onAir : Theme.border
    border.width: 2

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing
        anchors.rightMargin: Theme.spacing
        spacing: Theme.spacing

        Label {
            Layout.preferredWidth: Theme.colNumber
            leftPadding: Theme.cellPadding
            text: root.clock.currentNumber
            color: Theme.text
            font.pixelSize: 20
            font.bold: true
            elide: Text.ElideRight
        }

        Label {
            Layout.fillWidth: true
            leftPadding: Theme.cellPadding
            text: root.live ? root.clock.currentDescription
                            : qsTr("Standby — select an item and press Start")
            color: root.live ? Theme.text : Theme.textDim
            font.pixelSize: 20
            font.bold: root.live
            elide: Text.ElideRight
        }

        Label {
            Layout.preferredWidth: Theme.colLength
            rightPadding: Theme.cellPadding + Theme.lengthInset
            horizontalAlignment: Text.AlignRight
            text: root.clock.currentLengthText
            color: Theme.textDim
            font.family: Theme.monoFont
            font.pixelSize: 20
        }

        Label {
            Layout.preferredWidth: Theme.colBacktime
            rightPadding: Theme.cellPadding
            horizontalAlignment: Text.AlignRight
            text: root.clock.remainingText
            color: root.remainingColor
            font.family: Theme.monoFont
            font.pixelSize: 26
            font.bold: true
        }

        Rectangle {
            Layout.preferredWidth: Theme.colBig
            Layout.preferredHeight: 26
            radius: 3
            color: root.clock.paused ? Theme.pauseButton : root.live ? Theme.onAir : Theme.panelAlt

            Label {
                anchors.centerIn: parent
                text: root.clock.paused ? qsTr("PAUSED") : root.live ? qsTr("ON AIR") : qsTr("OFF")
                color: root.clock.paused ? Theme.background : root.live ? "white" : Theme.textDim
                font.pixelSize: 12
                font.bold: true
                font.letterSpacing: 1
            }
        }
    }
}
