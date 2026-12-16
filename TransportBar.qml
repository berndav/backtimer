import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Start/Pause (F5), Backup (F6), Next Item (F7).
//
// The first button is Start when stopped, Pause while running and Resume
// while paused. With Shift held it becomes Stop while running, and Reset
// (stop and go back to the first item) otherwise; its face changes as soon as
// Shift is pressed, so hovering shows what a click will do. Shift+F5 does the
// same from the keyboard.
RowLayout {
    id: root

    required property ShowClock clock
    required property RundownView view

    readonly property bool shiftStops: root.clock.running && !root.clock.paused

    // F5 / click.
    function primaryAction() {
        root.clock.toggle(root.view.selectedRow)
    }

    // Shift+F5 / Shift+click.
    function shiftAction() {
        if (root.shiftStops) {
            root.clock.stop()
        } else {
            root.clock.stop()
            root.view.selectRow(0)
        }
    }

    readonly property string primaryName: !root.clock.running ? qsTr("Start")
                                          : root.clock.paused ? qsTr("Resume")
                                          : qsTr("Pause")
    readonly property string shiftName: root.shiftStops ? qsTr("Stop") : qsTr("Reset")

    spacing: 12

    Button {
        id: mainButton
        readonly property bool shifted: KeyState.shift
        Layout.fillWidth: true
        Layout.preferredHeight: 56
        text: mainButton.shifted
              ? (root.shiftStops ? qsTr("■  Stop   (⇧F5)") : qsTr("⏮  Reset   (⇧F5)"))
              : !root.clock.running ? qsTr("▶  Start   (F5)")
              : root.clock.paused ? qsTr("▶  Resume   (F5)")
              : qsTr("❚❚  Pause   (F5)")
        font.pixelSize: 18
        font.bold: true
        focusPolicy: Qt.NoFocus
        palette.button: mainButton.shifted ? (root.shiftStops ? Theme.stopButton : Theme.resetButton)
                        : root.clock.running && !root.clock.paused ? Theme.pauseButton
                        : Theme.startButton
        palette.buttonText: mainButton.shifted || root.clock.paused || !root.clock.running ? "white" : Theme.background
        ToolTip.visible: Preferences.showTooltips && hovered
        ToolTip.delay: 800
        ToolTip.text: mainButton.shifted
                      ? (root.shiftStops ? qsTr("Stops the show") : qsTr("Stops the show and goes back to the first item"))
                      : !root.clock.running ? qsTr("Starts the show from the selected item\nShift: Reset")
                      : root.clock.paused ? qsTr("Carries on with the paused item\nShift: Reset")
                      : qsTr("Holds the on-air item's time (the pad keeps following the clock)\nShift: Stop")
        onClicked: {
            if (KeyState.shiftNow())
                root.shiftAction()
            else
                root.primaryAction()
        }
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
