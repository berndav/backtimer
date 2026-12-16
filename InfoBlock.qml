import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// A small caption over a large monospaced value.
ColumnLayout {
    id: root

    property string title
    property string value
    property color valueColor: Theme.text
    property int valueSize: 28
    // Qt.AlignLeft or Qt.AlignRight: lines up caption and value on that side.
    property int alignment: Qt.AlignLeft

    spacing: 2

    Label {
        Layout.alignment: root.alignment
        text: root.title
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 1
    }

    Label {
        Layout.alignment: root.alignment
        text: root.value
        color: root.valueColor
        font.family: Theme.monoFont
        font.pixelSize: root.valueSize
        font.bold: true
    }
}
