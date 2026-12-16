import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Caption plus an HH:mm:ss entry field (digits fill from the right).
ColumnLayout {
    id: root

    property string title
    property string value
    // Side of the field the caption sits on (Qt.AlignLeft or Qt.AlignRight).
    property int titleAlignment: Qt.AlignLeft
    // Side of the box the digits sit on (TextInput.AlignLeft / AlignRight / AlignHCenter).
    property int digitsAlignment: TextInput.AlignHCenter

    signal edited(string time)
    signal tabbedOut(bool forward)

    function enter(forward) {
        field.enter(forward)
    }

    spacing: 2

    Label {
        Layout.alignment: root.titleAlignment
        text: root.title
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 1
    }

    // Width of the widest value, so the box hugs the digits.
    TextMetrics {
        id: digitsMetrics
        font: field.font
        text: "00:00:00"
    }

    DigitEntryField {
        id: field
        // Just the digits plus the field's own padding and a few pixels each side.
        Layout.preferredWidth: Math.ceil(digitsMetrics.advanceWidth) + field.leftPadding + field.rightPadding + 8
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
        horizontalAlignment: root.digitsAlignment
        tipText: Tooltips.startEndField
        onCommitted: entered => root.edited(entered)
        onTabbedOut: forward => root.tabbedOut(forward)
    }
}
