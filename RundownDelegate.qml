import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

Rectangle {
    id: root

    required property int index
    required property string number
    required property string description
    required property string lengthText
    required property string backtime
    required property bool bigTimer

    property Rundown rundown
    property int onAirIndex: -1

    readonly property bool isOnAir: index === onAirIndex
    readonly property bool isDone: onAirIndex >= 0 && index < onAirIndex
    readonly property bool isSelected: ListView.isCurrentItem

    signal lengthTabbedOut(bool forward)

    function focusLength(forward) {
        lengthField.enter(forward)
    }

    function select() {
        root.ListView.view.currentIndex = root.index
    }

    implicitHeight: Theme.rowHeight
    color: isOnAir ? Theme.onAirSoft
         : isSelected ? Theme.selected
         : (index % 2 ? Theme.panelAlt : Theme.panel)

    TapHandler {
        onTapped: root.select()
    }

    Rectangle {
        width: 4
        height: parent.height
        color: Theme.onAir
        visible: root.isOnAir
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing
        anchors.rightMargin: Theme.spacing
        spacing: Theme.spacing

        CellField {
            Layout.preferredWidth: Theme.colNumber
            sourceText: root.number
            dimmed: root.isDone
            onFocusGained: root.select()
            onCommitted: entered => root.rundown.setNumber(root.index, entered)
        }

        CellField {
            Layout.fillWidth: true
            sourceText: root.description
            dimmed: root.isDone
            placeholderText: qsTr("Description")
            onFocusGained: root.select()
            onCommitted: entered => root.rundown.setDescription(root.index, entered)
        }

        DigitEntryField {
            id: lengthField
            Layout.preferredWidth: Theme.colLength
            sourceText: root.lengthText
            dimmed: root.isDone
            minDigits: 4
            maxDigits: 6
            sideSpinner: true
            sideSpinnerVisible: root.isSelected || activeFocus
            ToolTip.visible: hovered
            ToolTip.delay: 800
            ToolTip.text: qsTr("Tab in or triple-click: type digits from the right (110 = 01:10; 1.30 = 01:30).\nClick: overwrite from there. Double-click: type into that part.\nUp/Down, the wheel or the arrows step the time.")
            onFocusGained: root.select()
            onCommitted: entered => root.rundown.setLengthText(root.index, entered)
            onTabbedOut: forward => root.lengthTabbedOut(forward)
        }

        Label {
            Layout.preferredWidth: Theme.colBacktime
            rightPadding: Theme.cellPadding
            horizontalAlignment: Text.AlignRight
            text: root.backtime
            color: root.isDone ? Theme.textDim : Theme.text
            font.family: Theme.monoFont
        }

        Item {
            Layout.preferredWidth: Theme.colBig
            Layout.fillHeight: true

            CheckBox {
                anchors.centerIn: parent
                checked: root.bigTimer
                focusPolicy: Qt.NoFocus
                ToolTip.visible: hovered
                ToolTip.delay: 800
                ToolTip.text: qsTr("Show the large countdown while this item is on air")
                onToggled: {
                    root.rundown.setBigTimer(root.index, checked)
                    checked = Qt.binding(() => root.bigTimer)
                }
            }
        }
    }
}
