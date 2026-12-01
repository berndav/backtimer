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

    spacing: 2

    Label {
        text: root.title
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 1
    }

    DigitEntryField {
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
        ToolTip.text: qsTr("Type digits; they fill from the right (e.g. 183000 = 18:30:00).\nOr click hours, minutes or seconds and use Up/Down, the wheel or the arrows.")
        onCommitted: entered => root.edited(entered)
    }
}
