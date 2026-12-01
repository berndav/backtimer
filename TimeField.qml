import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Caption plus an HH:mm:ss entry field (digits fill from the right).
ColumnLayout {
    id: root

    property string title
    property string value

    signal edited(string time)
    signal tabbedOut(bool forward)

    function enter(forward) {
        field.enter(forward)
    }

    spacing: 2

    Label {
        text: root.title
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 1
    }

    DigitEntryField {
        id: field
        Layout.preferredWidth: 168
        sourceText: root.value
        minDigits: 6
        maxDigits: 6
        wrapDay: true
        defaultSection: 1
        spinButtons: true
        font.pixelSize: 26
        horizontalAlignment: TextInput.AlignHCenter
        ToolTip.visible: hovered
        ToolTip.delay: 800
        ToolTip.text: qsTr("Click hours, minutes or seconds (or Tab in) to type into that part; Up/Down, the wheel or the arrows step it.\nClick right of the seconds to type digits that fill from the right (183000 = 18:30:00).")
        onCommitted: entered => root.edited(entered)
        onTabbedOut: forward => root.tabbedOut(forward)
    }
}
