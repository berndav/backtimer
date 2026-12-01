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
        Layout.preferredWidth: 150
        sourceText: root.value
        minDigits: 6
        maxDigits: 6
        font.pixelSize: 26
        horizontalAlignment: TextInput.AlignHCenter
        ToolTip.visible: hovered
        ToolTip.delay: 800
        ToolTip.text: qsTr("Type digits; they fill from the right (e.g. 183000 = 18:30:00)")
        onCommitted: entered => root.edited(entered)
    }
}
