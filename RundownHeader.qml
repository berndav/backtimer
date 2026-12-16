import QtQuick
import QtQuick.Layouts
import Backtimer

Rectangle {
    implicitHeight: 32
    color: Theme.header

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing
        anchors.rightMargin: Theme.spacing
        spacing: Theme.spacing

        HeaderLabel {
            Layout.preferredWidth: Theme.colNumber
            text: qsTr("#")
        }
        HeaderLabel {
            Layout.fillWidth: true
            text: qsTr("DESCRIPTION")
        }
        HeaderLabel {
            Layout.preferredWidth: Theme.colLength
            rightPadding: Theme.cellPadding + Theme.lengthInset
            horizontalAlignment: Text.AlignRight
            text: qsTr("LENGTH")
        }
        HeaderLabel {
            Layout.preferredWidth: Theme.colBacktime
            horizontalAlignment: Text.AlignRight
            text: qsTr("BACKTIME")
        }
        HeaderLabel {
            Layout.preferredWidth: Theme.colBig
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("BIG TIMER")
        }
    }
}
