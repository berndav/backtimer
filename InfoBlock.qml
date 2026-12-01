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

    spacing: 2

    Label {
        text: root.title
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 1
    }

    Label {
        text: root.value
        color: root.valueColor
        font.family: Theme.monoFont
        font.pixelSize: root.valueSize
        font.bold: true
    }
}
