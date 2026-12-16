import QtQuick
import QtQuick.Controls
import Backtimer

// TextField that shows a model value, commits on Enter / focus loss,
// and snaps back to the model value afterwards (or on Escape).
TextField {
    id: root

    property string sourceText
    property bool dimmed: false
    property color textColor: dimmed ? Theme.textDim : Theme.text

    signal committed(string entered)
    signal focusGained()

    function revert() {
        text = Qt.binding(() => root.sourceText)
    }

    text: sourceText
    color: textColor
    leftPadding: Theme.cellPadding
    rightPadding: Theme.cellPadding
    selectByMouse: true

    onEditingFinished: {
        root.committed(root.text)
        root.revert()
    }
    onActiveFocusChanged: {
        if (activeFocus)
            root.focusGained()
        else if (!acceptableInput)
            root.revert()
    }
    Keys.onEscapePressed: {
        root.revert()
        root.focus = false
    }
}
