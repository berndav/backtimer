import QtQuick
import QtQuick.Controls
import Backtimer

// TextField that shows a model value, commits on Enter / focus loss,
// and snaps back to the model value afterwards (or on Escape). Enter and Esc
// both leave the field. Tab / Shift+Tab emit tabbedOut so the rundown can
// run its own tab order; enter() focuses the field as if tabbed into.
TextField {
    id: root

    property string sourceText
    property bool dimmed: false
    property color textColor: dimmed ? Theme.textDim : Theme.text

    signal committed(string entered)
    signal focusGained()
    signal tabbedOut(bool forward)

    function enter(forward) {
        root.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
        root.selectAll()
    }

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
    // Leaving the field commits (onEditingFinished on focus loss).
    Keys.onReturnPressed: root.focus = false
    Keys.onEnterPressed: root.focus = false
    Keys.onTabPressed: root.tabbedOut(true)
    Keys.onBacktabPressed: root.tabbedOut(false)
}
