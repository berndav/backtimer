pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Header + editable item list + edit buttons.
ColumnLayout {
    id: root

    required property Rundown rundown
    required property ShowClock clock

    readonly property int selectedRow: list.currentIndex

    // Tab goes along each row (number, description, length), row by row;
    // past the first or last row it leaves.
    signal rowsTabbedOut(bool forward)

    function enterRows(forward) {
        if (root.rundown.count === 0)
            return false
        return root.focusRow(forward ? 0 : root.rundown.count - 1, forward)
    }

    function selectRow(row) {
        if (row < 0 || row >= root.rundown.count)
            return
        list.currentIndex = row
        list.positionViewAtIndex(row, ListView.Contain)
    }

    function focusRow(row, forward) {
        list.currentIndex = row
        list.positionViewAtIndex(row, ListView.Contain)
        const item = list.itemAtIndex(row) as RundownDelegate
        if (!item)
            return false
        item.enterRow(forward)
        return true
    }

    function tabFromRow(row, forward) {
        const next = row + (forward ? 1 : -1)
        if (next < 0 || next >= root.rundown.count)
            root.rowsTabbedOut(forward)
        else
            root.focusRow(next, forward)
    }

    function addItem() {
        list.currentIndex = root.rundown.appendItem()
        list.positionViewAtEnd()
    }

    function insertItem() {
        list.currentIndex = root.rundown.insertItem(Math.max(0, list.currentIndex))
    }

    function deleteItem() {
        const row = list.currentIndex
        if (row < 0)
            return
        root.rundown.removeItem(row)
        list.currentIndex = Math.min(row, root.rundown.count - 1)
    }

    function moveUp() {
        const row = list.currentIndex
        if (row > 0 && root.rundown.moveItem(row, row - 1))
            list.currentIndex = row - 1
    }

    function moveDown() {
        const row = list.currentIndex
        if (row >= 0 && row < root.rundown.count - 1 && root.rundown.moveItem(row, row + 1))
            list.currentIndex = row + 1
    }

    function renumber() {
        root.rundown.renumber()
    }

    spacing: 0

    RundownHeader {
        Layout.fillWidth: true
    }

    ListView {
        id: list

        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        model: root.rundown
        boundsBehavior: Flickable.StopAtBounds
        highlightMoveDuration: 0
        ScrollBar.vertical: ScrollBar {}

        delegate: RundownDelegate {
            id: rowDelegate
            width: list.width
            rundown: root.rundown
            onAirIndex: root.clock.currentIndex
            onRowTabbedOut: forward => root.tabFromRow(rowDelegate.index, forward)
        }
    }

    Connections {
        target: root.clock
        function onCurrentIndexChanged() {
            if (root.clock.currentIndex >= 0)
                list.positionViewAtIndex(root.clock.currentIndex, ListView.Contain)
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: editBar.implicitHeight + 12
        color: Theme.header

        RowLayout {
            id: editBar
            anchors.fill: parent
            anchors.leftMargin: Theme.spacing
            anchors.rightMargin: Theme.spacing
            spacing: 6

            Button {
                text: qsTr("Add")
                focusPolicy: Qt.NoFocus
                onClicked: root.addItem()
            }
            Button {
                text: qsTr("Insert Above")
                focusPolicy: Qt.NoFocus
                onClicked: root.insertItem()
            }
            Button {
                text: qsTr("Delete")
                focusPolicy: Qt.NoFocus
                enabled: list.currentIndex >= 0
                onClicked: root.deleteItem()
            }
            Button {
                text: qsTr("Move Up")
                focusPolicy: Qt.NoFocus
                enabled: list.currentIndex > 0
                onClicked: root.moveUp()
            }
            Button {
                text: qsTr("Move Down")
                focusPolicy: Qt.NoFocus
                enabled: list.currentIndex >= 0 && list.currentIndex < root.rundown.count - 1
                onClicked: root.moveDown()
            }
            Button {
                text: qsTr("Renumber")
                focusPolicy: Qt.NoFocus
                onClicked: root.renumber()
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: qsTr("%n item(s) · total %1", "", root.rundown.count).arg(root.rundown.totalText)
                color: Theme.textDim
            }
        }
    }
}
