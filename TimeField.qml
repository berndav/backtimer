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
        sectionSpinners: true
        // Room for the ▲ above and ▼ below each part.
        Layout.topMargin: field.spinHeight + 1
        Layout.bottomMargin: field.spinHeight + 1
        font.pixelSize: 26
        horizontalAlignment: TextInput.AlignHCenter
        ToolTip.visible: hovered
        ToolTip.delay: 800
        ToolTip.text: qsTr("Tab in or triple-click: type digits from the right (183000 = 18:30:00; 18.30. = 18:30:00).\nClick: overwrite from there. Double-click: type into that part.\nUp/Down, the wheel or the arrows step the time.")
        onCommitted: entered => root.edited(entered)
        onTabbedOut: forward => root.tabbedOut(forward)
    }
}
