import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Large countdown for the on-air item (left, only when that item's
// "Big timer" box is ticked), show timing (middle) and the pad (right).
Item {
    id: root

    required property Rundown rundown
    required property ShowClock clock

    signal timingTabbedOut(bool forward)

    function enterTiming(forward) {
        timingBox.enter(forward)
    }

    readonly property bool showBig: clock.running && clock.currentBigTimer
    readonly property color countdownColor: clock.overrun ? Theme.over
                                          : clock.remainingSeconds <= 10 ? Theme.under
                                          : Theme.text

    implicitHeight: Math.max(150, timingBox.implicitHeight)

    RowLayout {
        anchors.fill: parent
        spacing: 12

        // The two side panels share whatever width TimingBox doesn't need.
        Item {
            Layout.preferredWidth: 420
            Layout.minimumWidth: 200
            Layout.fillWidth: true
            Layout.fillHeight: true

            Rectangle {
                anchors.fill: parent
                visible: root.showBig
                radius: 6
                color: "black" //root.clock.overrun ? Theme.onAirSoft : Theme.panel
                border.color: root.countdownColor
                border.width: 2

                Label {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.margins: 8
                    text: root.clock.overrun ? qsTr("OVERRUN") : qsTr("REMAINING")
                    color: Theme.textDim
                    font.pixelSize: 11
                    font.bold: true
                    font.letterSpacing: 1
                }

                Label {
                    anchors.fill: parent
                    anchors.topMargin: 18
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    text: root.clock.remainingText
                    color: root.countdownColor
                    font.family: Theme.monoFont
                    font.bold: true
                    font.pixelSize: 120
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 24
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Rectangle {
                anchors.fill: parent
                visible: !root.showBig
                radius: 6
                color: "black" //Theme.background
                border.color: Theme.border

                Label {
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    //anchors.centerIn: parent
                    text: root.clock.running ? qsTr("Large timer off for this item")
                                             : qsTr("Large timer")
                    color: Theme.textDim
                }
            }
        }

        TimingBox {
            id: timingBox
            // Never narrower than its contents, so nothing spills over the
            // neighbouring panels.
            Layout.minimumWidth: timingBox.implicitWidth
            Layout.preferredWidth: timingBox.implicitWidth
            Layout.fillHeight: true
            rundown: root.rundown
            clock: root.clock
            onTabbedOut: forward => root.timingTabbedOut(forward)
        }

        PadDisplay {
            Layout.preferredWidth: 420
            Layout.minimumWidth: 200
            Layout.fillWidth: true
            Layout.fillHeight: true
            clock: root.clock
        }
    }
}
