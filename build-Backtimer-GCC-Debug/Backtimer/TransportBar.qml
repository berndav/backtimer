import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

RowLayout {
    id: root

    required property ShowClock clock
    required property int selectedRow

    spacing: 12

    Button {
        Layout.fillWidth: true
        Layout.preferredHeight: 56
        text: root.clock.running ? qsTr("■  Stop   (F5)") : qsTr("▶  Start   (F5)")
        font.pixelSize: 18
        font.bold: true
        focusPolicy: Qt.NoFocus
        palette.button: root.clock.running ? Theme.stopButton : Theme.startButton
        palette.buttonText: "white"
        ToolTip.visible: hovered && !root.clock.running
        ToolTip.delay: 800
        ToolTip.text: qsTr("Starts the show from the selected item")
        onClicked: root.clock.toggle(root.selectedRow)
    }

    Button {
        Layout.fillWidth: true
        Layout.preferredHeight: 56
        text: qsTr("◀◀  Backup   (F6)")
        font.pixelSize: 18
        font.bold: true
        focusPolicy: Qt.NoFocus
        enabled: root.clock.running
        onClicked: root.clock.backup()
    }

    Button {
        Layout.fillWidth: true
        Layout.preferredHeight: 56
        text: qsTr("Next Item  ▶▶   (F7)")
        font.pixelSize: 18
        font.bold: true
        focusPolicy: Qt.NoFocus
        enabled: root.clock.running
        onClicked: root.clock.next()
    }
}
