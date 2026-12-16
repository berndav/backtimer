import QtQuick
import QtQuick.Layouts
import Backtimer

// Show timing in two rows: show start beside the time of day, show end beside
// "time to show" / "time to end". Sits in the middle of
// BigTimerPanel, between the countdown and the pad.
Rectangle {
    id: root

    required property Rundown rundown
    required property ShowClock clock

    // Tab order: start (hh, mm, ss), end, then out to the rundown lengths.
    signal tabbedOut(bool forward)

    function enter(forward) {
        if (forward)
            startField.enter(true)
        else
            endField.enter(false)
    }

    implicitWidth: layout.implicitWidth + 32
    implicitHeight: layout.implicitHeight + 24
    color: Theme.panel
    radius: 6
    border.color: Theme.border

    // Two rows; in each, the left item is anchored to the left edge and the
    // right item to the right edge, tops aligned so the captions line up.
    ColumnLayout {
        id: layout
        anchors.centerIn: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 24

            TimeField {
                id: startField
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
                title: qsTr("SHOW START")
                value: root.rundown.startTime
                onEdited: time => root.rundown.setStartTime(time)
                onTabbedOut: forward => forward ? endField.enter(true) : root.tabbedOut(false)
            }

            Item {
                Layout.fillWidth: true
            }

            TimeOfDayBlock {
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                clock: root.clock
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 24

            TimeField {
                id: endField
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
                title: qsTr("SHOW END")
                value: root.rundown.endTime
                onEdited: time => root.rundown.setEndTime(time)
                onTabbedOut: forward => forward ? root.tabbedOut(true) : startField.enter(false)
            }

            Item {
                Layout.fillWidth: true
            }

            // Red and counting up past the end while the rundown is still running.
            // Blank once the show is over; the space is kept so nothing shifts.
            InfoBlock {
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                title: root.clock.timeToMode === ShowClock.TimeToShow ? qsTr("TIME TO SHOW")
                     : root.clock.timeToMode === ShowClock.TimeToEnd ? qsTr("TIME TO END")
                     : root.clock.timeToMode === ShowClock.TimePastEnd ? qsTr("TIME PAST END")
                     : " "
                value: root.clock.timeToText.length > 0 ? root.clock.timeToText : " "
                valueColor: root.clock.timeToMode === ShowClock.TimePastEnd ? Theme.over : Theme.text
                valueSize: 26 // same as show start/end
                alignment: Qt.AlignRight // under the time of day
            }
        }
    }
}
