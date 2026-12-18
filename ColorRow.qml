import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// One row of PreferencesWindow: a name, a sample time in the colour and font,
// a font list, and buttons to change the colour or put the defaults back.
RowLayout {
    id: root

    property string name
    property color swatch
    property string fontFamily
    property bool showFont: true
    property string sampleText: "18:00:00"
    // Installed font families, listed once by PreferencesWindow for every row.
    property var fontFamilies: []

    signal chooseRequested()
    signal fontChosen(string family)
    signal resetRequested()

    spacing: 12

    Label {
        Layout.preferredWidth: 120
        text: root.name
    }

    Rectangle {
        Layout.preferredWidth: 220
        Layout.preferredHeight: sample.implicitHeight + 10
        color: Theme.background
        radius: 4
        border.color: Theme.border

        Label {
            id: sample
            anchors.centerIn: parent
            text: root.sampleText
            color: root.swatch
            font.family: root.fontFamily
            font.pixelSize: 20
            font.bold: true
        }
    }

    ComboBox {
        id: fontBox
        Layout.preferredWidth: 200
        visible: root.showFont
        model: root.fontFamilies
        // count makes this re-run once the model is loaded (find() alone isn't tracked).
        currentIndex: fontBox.count > 0 ? fontBox.find(root.fontFamily) : -1
        onActivated: root.fontChosen(fontBox.currentText)
    }

    // Keeps the buttons lined up on rows without a font list.
    Item {
        Layout.preferredWidth: fontBox.Layout.preferredWidth
        visible: !root.showFont
    }

    Button {
        text: qsTr("Colour…")
        onClicked: root.chooseRequested()
    }

    Button {
        text: qsTr("Default")
        onClicked: root.resetRequested()
    }
}
