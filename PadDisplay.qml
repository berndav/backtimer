import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Pad: positive = under (spare time to fill), negative = over.
Rectangle {
    id: root

    required property ShowClock clock

    readonly property int pad: clock.padSeconds
    readonly property color padColor: pad > 0 ? Theme.under : pad < 0 ? Theme.over : Theme.onTime

    radius: 6
    color: Theme.panel
    border.color: root.padColor
    border.width: 2

    Label {
        anchors.top: parent.top
        //anchors.left: parent.left
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.margins: 8
        // Shrinks to fit when the panel narrows (TimingBox keeps its full width).
        width: parent.width - 16
        horizontalAlignment: Text.AlignHCenter
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 16
        text: root.pad > 0 ? qsTr("PAD · UNDER")
            : root.pad < 0 ? qsTr("PAD · OVER")
            : qsTr("PAD · ON TIME")
        color: root.padColor
        font.pixelSize: 40
        font.bold: true
        font.letterSpacing: 1
    }

    Label {
        anchors.fill: parent
        anchors.topMargin: 40
        anchors.bottomMargin: 0
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        text: root.clock.padText
        color: root.padColor
        font.family: Theme.monoFont
        font.bold: true
        font.pixelSize: 80
        fontSizeMode: Text.Fit
        minimumPixelSize: 24
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    // Label {
    //     anchors.bottom: parent.bottom
    //     anchors.horizontalCenter: parent.horizontalCenter
    //     anchors.bottomMargin: 6
    //     text: root.clock.running
    //           ? qsTr("Live · projected end %1").arg(root.clock.projectedEndText)
    //           : qsTr("Planned · items end %1").arg(root.clock.projectedEndText)
    //     color: Theme.textDim
    //     font.pixelSize: 11
    // }
}
