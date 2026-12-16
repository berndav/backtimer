import QtQuick
import QtQuick.Controls
import Backtimer

// Help > Backtimer Help: the user guide (help/help.md) in its own window, so
// it can stay open beside the rundown.
ApplicationWindow {
    id: root

    width: 720
    height: 760
    minimumWidth: 420
    minimumHeight: 300
    color: Theme.background
    title: qsTr("Backtimer Help")

    ScrollView {
        id: scroller
        anchors.fill: parent

        TextArea {
            readOnly: true
            textFormat: TextEdit.RichText
            text: HelpText.html
            wrapMode: TextEdit.Wrap
            leftPadding: 24
            rightPadding: 24
            topPadding: 16
            bottomPadding: 24
            font.pixelSize: 14
            color: Theme.text
            selectByMouse: true
            palette.link: Theme.editing
            background: null
            onLinkActivated: link => Qt.openUrlExternally(link)
        }
    }

    function showHelp() {
        SessionLog.action(qsTr("Help opened"))
        root.show()
        root.raise()
        root.requestActivate()
    }
}
