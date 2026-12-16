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

    // Item colour rule from Preferences (by description prefix), or null.
    readonly property var colourRule: Preferences.itemColourFor(root.description)
    readonly property bool coloured: root.colourRule !== null
    // Done rows fade toward the panel colour.
    readonly property color ruleBackground: root.coloured
                                            ? (root.isDone ? Qt.tint(root.colourRule.background, Qt.alpha(Theme.panel, 0.55))
                                                           : root.colourRule.background)
                                            : "transparent"
    readonly property color textColor: root.coloured
                                       ? (root.isDone ? Qt.tint(root.colourRule.text, Qt.alpha(root.ruleBackground, 0.45))
                                                      : root.colourRule.text)
                                       : root.isDone ? Theme.textDim : Theme.text
    // Text field boxes: a shade darker than a coloured row, so the cells still show.
    readonly property color fieldColor: root.coloured ? Qt.darker(root.ruleBackground, 1.08) : Theme.fieldBase

    // Tab goes number -> description -> length; past either end of the row.
    signal rowTabbedOut(bool forward)

    // Tab into the row: forward on the number, backward on the length.
    function enterRow(forward) {
        if (forward)
            numberField.enter(true)
        else
            lengthField.enter(false)
    }

    function select() {
        root.ListView.view.currentIndex = root.index
    }

    implicitHeight: Theme.rowHeight
    // The on-air row always has a red border (plus the red bar). A coloured
    // row keeps its colour when selected, shown by a blue border instead.
    color: coloured ? ruleBackground
         : isOnAir ? Theme.onAirSoft
         : isSelected ? Theme.selected
         : (index % 2 ? Theme.panelAlt : Theme.panel)
    border.width: isOnAir || (coloured && isSelected) ? 3 : 0
    border.color: isOnAir ? Theme.onAir : Theme.editing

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
            id: numberField
            Layout.preferredWidth: Theme.colNumber
            sourceText: root.number
            textColor: root.textColor
            palette.base: root.fieldColor
            onFocusGained: root.select()
            onCommitted: entered => root.rundown.setNumber(root.index, entered)
            onTabbedOut: forward => forward ? descriptionField.enter(true) : root.rowTabbedOut(false)
        }

        CellField {
            id: descriptionField
            Layout.fillWidth: true
            sourceText: root.description
            textColor: root.textColor
            palette.base: root.fieldColor
            placeholderText: qsTr("Description")
            onFocusGained: root.select()
            onCommitted: entered => root.rundown.setDescription(root.index, entered)
            onTabbedOut: forward => forward ? lengthField.enter(true) : numberField.enter(false)
        }

        DigitEntryField {
            id: lengthField
            Layout.preferredWidth: Theme.colLength
            sourceText: root.lengthText
            textColor: root.textColor
            palette.base: root.fieldColor
            minDigits: 4
            maxDigits: 6
            sideSpinner: true
            sideSpinnerVisible: root.isSelected || activeFocus
            ToolTip.visible: hovered
            ToolTip.delay: 800
            ToolTip.text: qsTr("Tab in or triple-click: type digits from the right (110 = 01:10; 1.30 = 01:30).\nClick: overwrite from there. Double-click: type into that part.\nUp/Down, the wheel or the arrows step the time.")
            onFocusGained: root.select()
            onCommitted: entered => root.rundown.setLengthText(root.index, entered)
            onTabbedOut: forward => forward ? root.rowTabbedOut(true) : descriptionField.enter(false)
        }

        Label {
            Layout.preferredWidth: Theme.colBacktime
            rightPadding: Theme.cellPadding
            horizontalAlignment: Text.AlignRight
            text: root.backtime
            color: root.textColor
            font.family: Theme.monoFont
        }

        Item {
            Layout.preferredWidth: Theme.colBig
            Layout.fillHeight: true

            CheckBox {
                anchors.centerIn: parent
                checked: root.bigTimer
                focusPolicy: Qt.NoFocus
                // Box and tick in the row's colours on coloured rows.
                palette.base: root.fieldColor
                palette.text: root.textColor
                palette.windowText: root.textColor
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
