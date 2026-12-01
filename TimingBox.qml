import QtQuick
import QtQuick.Layouts
import Backtimer

// Show timing in two columns: desired start/end on the left, time of day over
// "time to show" / "time to end" on the right. Sits in the middle of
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

    implicitWidth: layout.implicitWidth + 48
    implicitHeight: layout.implicitHeight + 24
    color: Theme.panel
    radius: 6
    border.color: Theme.border

    RowLayout {
        id: layout
        anchors.centerIn: parent
        spacing: 32

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            spacing: 8

            TimeField {
                id: startField
                title: qsTr("SHOW START")
                value: root.rundown.startTime
                onEdited: time => root.rundown.setStartTime(time)
                onTabbedOut: forward => forward ? endField.enter(true) : root.tabbedOut(false)
            }

            TimeField {
                id: endField
                title: qsTr("SHOW END")
                value: root.rundown.endTime
                onEdited: time => root.rundown.setEndTime(time)
                onTabbedOut: forward => forward ? root.tabbedOut(true) : startField.enter(false)
            }
        }

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            spacing: 8

            InfoBlock {
                title: qsTr("TIME OF DAY")
                value: root.clock.timeOfDay
                valueSize: 36
            }

            // Red and counting up past the end while the rundown is still running.
            // Blank once the show is over; the space is kept so nothing shifts.
            InfoBlock {
                title: root.clock.timeToMode === ShowClock.TimeToShow ? qsTr("TIME TO SHOW")
                     : root.clock.timeToMode === ShowClock.TimeToEnd ? qsTr("TIME TO END")
                     : root.clock.timeToMode === ShowClock.TimePastEnd ? qsTr("TIME PAST END")
                     : " "
                value: root.clock.timeToText.length > 0 ? root.clock.timeToText : " "
                valueColor: root.clock.timeToMode === ShowClock.TimePastEnd ? Theme.over : Theme.text
                valueSize: 36
            }
        }
    }
}
