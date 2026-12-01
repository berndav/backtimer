import QtQuick
import QtQuick.Controls
import Backtimer

// Right-to-left ("calculator style") time entry.
//
// Digits enter at the right and push earlier digits left across the colons:
// typing 1, 1, 0 shows 00:01 -> 00:11 -> 01:10. Overflowing fields are
// normalised on commit by the model, so 70 (shown as 00:70) becomes 01:10.
//
//   first digit typed   replaces the current value
//   Backspace           removes the rightmost digit (digits shift right)
//   Delete              clears to zero
//   Enter / focus out   commits
//   Esc                 cancels
TextField {
    id: root

    property string sourceText          // committed value from the model
    property int minDigits: 4           // 4 = mm:ss, 6 = hh:mm:ss
    property int maxDigits: 6
    property bool dimmed: false

    property string digits: ""
    property bool editing: false

    signal committed(string entered)
    signal focusGained()

    function format(d) {
        let s = d.padStart(root.minDigits, "0")
        let out = ""
        while (s.length > 2) {
            out = ":" + s.slice(-2) + out
            s = s.slice(0, -2)
        }
        return s + out
    }

    function digitsOf(value) {
        return value.replace(/\D/g, "").replace(/^0+/, "")
    }

    function pushDigit(d) {
        const base = root.editing ? root.digits : ""
        root.digits = (base + d).slice(-root.maxDigits)
        root.editing = true
    }

    function backspace() {
        const base = root.editing ? root.digits : digitsOf(root.sourceText)
        root.digits = base.slice(0, -1)
        root.editing = true
    }

    function clear() {
        root.digits = ""
        root.editing = true
    }

    function commit() {
        if (!root.editing)
            return
        const value = format(root.digits)
        root.editing = false
        root.committed(value)
    }

    function cancel() {
        root.editing = false
    }

    text: editing ? format(digits) : sourceText
    color: editing ? Theme.editing : dimmed ? Theme.textDim : Theme.text
    leftPadding: Theme.cellPadding
    rightPadding: Theme.cellPadding
    font.family: Theme.monoFont
    horizontalAlignment: TextInput.AlignRight
    selectByMouse: false
    inputMethodHints: Qt.ImhDigitsOnly

    onTextChanged: cursorPosition = text.length

    onActiveFocusChanged: {
        if (activeFocus) {
            root.editing = false
            root.focusGained()
        } else {
            root.commit()
        }
    }

    // Handle every key ourselves so the TextInput never edits the text directly.
    Keys.onPressed: function (event) {
        switch (event.key) {
        case Qt.Key_Tab:
        case Qt.Key_Backtab:
            event.accepted = false // let focus move on (commit happens on focus out)
            return
        case Qt.Key_Return:
        case Qt.Key_Enter:
            root.commit()
            break
        case Qt.Key_Escape:
            root.cancel()
            root.focus = false
            break
        case Qt.Key_Backspace:
            root.backspace()
            break
        case Qt.Key_Delete:
            root.clear()
            break
        default:
            if (/^[0-9]$/.test(event.text))
                root.pushDigit(event.text)
        }
        event.accepted = true
    }
}
