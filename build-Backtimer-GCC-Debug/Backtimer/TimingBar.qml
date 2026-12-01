import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Top strip: time of day, desired start/end and totals, spread evenly.
Rectangle {
    id: root

    required property Rundown rundown
    required property ShowClock clock

    implicitHeight: layout.implicitHeight + 24
    color: Theme.panel
    radius: 6
    border.color: Theme.border

    RowLayout {
        id: layout
        anchors.fill: parent
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        spacing: 0

        InfoBlock {
            title: qsTr("TIME OF DAY")
            value: root.clock.timeOfDay
            valueSize: 44
        }

        Item { Layout.fillWidth: true }

        TimeField {
            title: qsTr("SHOW START")
            value: root.rundown.startTime
            onEdited: time => root.rundown.setStartTime(time)
        }

        Item { Layout.fillWidth: true }

        TimeField {
            title: qsTr("SHOW END")
            value: root.rundown.endTime
            onEdited: time => root.rundown.setEndTime(time)
        }

        Item { Layout.fillWidth: true }

        InfoBlock {
            title: qsTr("SLOT LENGTH")
            value: root.rundown.showLengthText
            valueSize: 26
        }

        Item { Layout.fillWidth: true }

        InfoBlock {
            title: qsTr("ITEMS TOTAL")
            value: root.rundown.totalText
            valueSize: 26
        }
    }
}
