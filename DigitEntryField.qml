pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Backtimer

// Right-to-left ("calculator style") time entry, with spinbox stepping.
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
//
// Spinbox stepping steps the section (hours, minutes or seconds) last clicked,
// which is underlined while the field has focus:
//
//   Up / Down           step the section by one
//   Left / Right        choose the section
//   mouse wheel         steps, but only while the field has focus, so
//                       scrolling the rundown can't change a value
//   ▲ / ▼ buttons       step (they take focus first); hold to repeat
//
// A stepped value is uncommitted (blue) like typed digits: Enter or focus out
// commits it, Esc cancels it.
TextField {
    id: root

    property string sourceText          // committed value from the model
    property int minDigits: 4           // 4 = mm:ss, 6 = hh:mm:ss
    property int maxDigits: 6
    property bool dimmed: false

    property bool wrapDay: false        // true for clock times: step around midnight
    property int defaultSection: 0      // 0 = seconds, 1 = minutes, 2 = hours
    property bool spinButtons: false    // reserve space for the ▲▼ buttons
    property bool spinButtonsVisible: spinButtons

    property string digits: ""
    property bool editing: false
    property bool stepped: false        // last change was a step: next digit replaces
    property int section: defaultSection

    readonly property int spinWidth: 16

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

    // "a:b:c" -> seconds; fields may overflow, as in TimeUtil::parseFields.
    function secondsOf(value) {
        return value.split(":").reduce((total, part) => total * 60 + (parseInt(part, 10) || 0), 0)
    }

    function pushDigit(d) {
        const base = root.editing && !root.stepped ? root.digits : ""
        root.digits = (base + d).slice(-root.maxDigits)
        root.stepped = false
        root.editing = true
    }

    function backspace() {
        const base = root.editing ? root.digits : digitsOf(root.sourceText)
        root.digits = base.slice(0, -1)
        root.stepped = false
        root.editing = true
    }

    function clear() {
        root.digits = ""
        root.stepped = false
        root.editing = true
    }

    function commit() {
        if (!root.editing)
            return
        const value = format(root.digits)
        root.editing = false
        root.stepped = false
        root.committed(value)
    }

    function cancel() {
        root.editing = false
        root.stepped = false
    }

    function sectionCount() {
        return root.text.split(":").length
    }

    function step(delta) {
        const day = 24 * 3600
        const unit = Math.pow(60, root.section)
        let secs = secondsOf(root.text) + delta * unit
        if (root.wrapDay)
            secs = ((secs % day) + day) % day
        else
            secs = Math.max(0, Math.min(day - 1, secs))

        const h = Math.floor(secs / 3600)
        const m = Math.floor(secs / 60) % 60
        const s = secs % 60
        const pad = n => String(n).padStart(2, "0")
        root.digits = digitsOf((h > 0 ? String(h) : "") + pad(m) + pad(s))
        root.stepped = true
        root.editing = true
    }

    function moveSection(delta) {
        root.section = Math.max(0, Math.min(sectionCount() - 1, root.section + delta))
    }

    // Character range [first, last) of a section, counted from the right.
    function sectionRange(index) {
        const parts = root.text.split(":")
        const i = parts.length - 1 - index
        if (i < 0)
            return null
        let first = 0
        for (let k = 0; k < i; ++k)
            first += parts[k].length + 1
        return { first: first, last: first + parts[i].length }
    }

    function stepFromButton(delta) {
        if (!root.activeFocus)
            root.forceActiveFocus(Qt.MouseFocusReason)
        root.step(delta)
    }

    text: editing ? format(digits) : sourceText
    color: editing ? Theme.editing : dimmed ? Theme.textDim : Theme.text
    leftPadding: Theme.cellPadding + (spinButtons ? spinWidth : 0)
    rightPadding: Theme.cellPadding
    font.family: Theme.monoFont
    horizontalAlignment: TextInput.AlignRight
    selectByMouse: false
    inputMethodHints: Qt.ImhDigitsOnly

    onTextChanged: cursorPosition = text.length

    onActiveFocusChanged: {
        if (activeFocus) {
            root.editing = false
            root.stepped = false
            root.focusGained()
        } else {
            root.commit()
            root.section = root.defaultSection
        }
    }

    // Clicking picks the section to step: count the colons right of the click.
    onPressed: function (event) {
        const pos = root.positionAt(event.x, event.y)
        root.section = (root.text.slice(pos).match(/:/g) || []).length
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
        case Qt.Key_Up:
            root.step(1)
            break
        case Qt.Key_Down:
            root.step(-1)
            break
        case Qt.Key_Left:
            root.moveSection(1)
            break
        case Qt.Key_Right:
            root.moveSection(-1)
            break
        default:
            if (/^[0-9]$/.test(event.text))
                root.pushDigit(event.text)
        }
        event.accepted = true
    }

    // Only while focused: otherwise the wheel passes through and scrolls the list.
    WheelHandler {
        enabled: root.activeFocus
        target: null
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        property real accumulated: 0
        onActiveChanged: accumulated = 0
        onWheel: function (event) {
            accumulated += event.angleDelta.y
            while (Math.abs(accumulated) >= 120) {
                const dir = accumulated > 0 ? 1 : -1
                root.step(dir)
                accumulated -= dir * 120
            }
        }
    }

    // Underline the section that stepping will change.
    // positionToRectangle() leaves out the padding (unlike cursorRectangle), so it
    // is added back here. cursorRectangle is read so this re-evaluates whenever
    // the text is laid out again (new text, resize, alignment).
    Rectangle {
        readonly property var range: root.activeFocus && root.cursorRectangle.height >= 0
                                     ? root.sectionRange(root.section) : null
        readonly property rect firstRect: range ? root.positionToRectangle(range.first) : Qt.rect(0, 0, 0, 0)
        readonly property rect lastRect: range ? root.positionToRectangle(range.last) : Qt.rect(0, 0, 0, 0)
        visible: range !== null
        x: root.leftPadding + firstRect.x
        y: root.topPadding + firstRect.y + firstRect.height
        width: lastRect.x - firstRect.x
        height: 2
        color: Theme.editing
    }

    Column {
        visible: root.spinButtons && root.spinButtonsVisible
        anchors.left: parent.left
        anchors.leftMargin: 2
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: [1, -1]

            delegate: Button {
                required property int modelData
                width: root.spinWidth
                height: Math.min(14, (root.height - 4) / 2)
                padding: 0
                flat: true
                autoRepeat: true
                focusPolicy: Qt.NoFocus
                text: modelData > 0 ? "▲" : "▼"
                font.pixelSize: 8
                palette.buttonText: Theme.textDim
                onClicked: root.stepFromButton(modelData)
            }
        }
    }
}
