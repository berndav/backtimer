pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Backtimer

// Time entry with two modes.
//
// SECTION mode (click on the hours, minutes or seconds digits, or Tab into the
// field). The section is highlighted and typing only changes that section:
// each digit enters at the right of the section and pushes its most
// significant digit out (30, type 4 -> 04, type 5 -> 45).
//
//   Tab / Shift+Tab     next / previous section; past the last (or first)
//                       section, on to the next (or previous) time field
//   Left / Right        previous / next section; Right past the seconds
//                       switches to calculator mode
//   Up / Down, wheel,   step the section by one (the wheel only while the
//   ▲ / ▼ buttons       field has focus, so scrolling can't change a value)
//   Backspace           removes the section's last digit (45 -> 04)
//   Delete              sets the section to 00
//
// CALCULATOR mode (click to the right of the last seconds digit). Digits enter
// at the right of the whole value and push earlier digits left across the
// colons: typing 1, 1, 0 shows 00:01 -> 00:11 -> 01:10. The first digit typed
// replaces the value; Backspace removes the rightmost digit, Delete clears.
//
// In both modes overflowing fields are normalised on commit by the model, so
// 00:70 becomes 01:10. Changes are uncommitted (blue) until Enter or focus
// out; Esc cancels.
TextField {
    id: root

    property string sourceText          // committed value from the model
    property int minDigits: 4           // 4 = mm:ss, 6 = hh:mm:ss
    property int maxDigits: 6
    property bool dimmed: false

    property bool wrapDay: false        // true for clock times: step around midnight
    property int defaultSection: 0      // for the ▲▼ buttons and wheel: 0 = ss, 1 = mm, 2 = hh
    property bool spinButtons: false    // reserve space for the ▲▼ buttons
    property bool spinButtonsVisible: spinButtons

    // "" (not focused), "section" or "calc"
    property string mode: ""
    property int section: 0             // counted from the right: 0 = ss, 1 = mm, 2 = hh

    property bool editing: false
    property string editText: ""        // uncommitted value shown while editing
    property string digits: ""          // calculator mode digits
    property bool calcFresh: true       // calculator mode: next digit replaces the value

    readonly property int spinWidth: 16

    signal committed(string entered)
    signal focusGained()
    signal tabbedOut(bool forward)      // Tab past the last section, or Shift+Tab past the first

    // Focus this field as if tabbed into: forward starts on the leftmost
    // section, backward on the seconds.
    function enter(forward) {
        if (root.activeFocus)
            root.enterSection(forward ? root.sectionCount() - 1 : 0)
        else
            root.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }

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

    function setEdit(value) {
        root.editText = value
        root.editing = true
    }

    function sectionCount() {
        return root.text.split(":").length
    }

    function enterSection(index) {
        root.section = Math.max(0, Math.min(root.sectionCount() - 1, index))
        root.mode = "section"
        Qt.callLater(root.applySelection)
    }

    function enterCalc() {
        if (root.mode !== "calc")
            root.calcFresh = true
        root.mode = "calc"
        Qt.callLater(root.applySelection)
    }

    // ---- section mode

    function sectionParts() {
        const parts = root.text.split(":")
        return { parts: parts, k: parts.length - 1 - root.section }
    }

    function typeInSection(d: string) {
        const p = sectionParts()
        if (p.k < 0)
            return
        p.parts[p.k] = (p.parts[p.k].padStart(2, "0") + d).slice(-2)
        root.setEdit(p.parts.join(":"))
    }

    function backspaceSection() {
        const p = sectionParts()
        if (p.k < 0)
            return
        p.parts[p.k] = ("0" + p.parts[p.k].padStart(2, "0")).slice(0, 2)
        root.setEdit(p.parts.join(":"))
    }

    function clearSection() {
        const p = sectionParts()
        if (p.k < 0)
            return
        p.parts[p.k] = "00"
        root.setEdit(p.parts.join(":"))
    }

    function step(delta) {
        if (root.mode !== "section")
            root.enterSection(root.defaultSection)
        const day = 24 * 3600
        let secs = secondsOf(root.text) + delta * Math.pow(60, root.section)
        if (root.wrapDay)
            secs = ((secs % day) + day) % day
        else
            secs = Math.max(0, Math.min(day - 1, secs))

        const h = Math.floor(secs / 3600)
        const m = Math.floor(secs / 60) % 60
        const s = secs % 60
        const pad = n => String(n).padStart(2, "0")
        if (root.minDigits >= 6)
            root.setEdit(pad(h) + ":" + pad(m) + ":" + pad(s))
        else // lengths: mm:ss under an hour, h:mm:ss from an hour up (as the model shows them)
            root.setEdit((h > 0 ? h + ":" + pad(m) : pad(m)) + ":" + pad(s))
    }

    // ---- calculator mode

    function pushDigit(d) {
        root.digits = ((root.calcFresh ? "" : root.digits) + d).slice(-root.maxDigits)
        root.calcFresh = false
        root.setEdit(format(root.digits))
    }

    function backspace() {
        const base = root.calcFresh ? digitsOf(root.text) : root.digits
        root.digits = base.slice(0, -1)
        root.calcFresh = false
        root.setEdit(format(root.digits))
    }

    function clear() {
        root.digits = ""
        root.calcFresh = false
        root.setEdit(format(""))
    }

    // ---- both

    function commit() {
        if (!root.editing)
            return
        const value = root.editText
        root.editing = false
        root.calcFresh = true
        root.committed(value)
    }

    function cancel() {
        root.editing = false
        root.calcFresh = true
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

    // Section mode shows the section as the text selection; otherwise the
    // cursor sits at the end. Called later because the TextInput's own mouse
    // handling moves the cursor (clearing any selection) after our handlers run.
    function applySelection() {
        if (!root.activeFocus) {
            root.cursorPosition = root.text.length
            return
        }
        const range = root.mode === "section" ? root.sectionRange(root.section) : null
        if (range)
            root.select(range.first, range.last)
        else {
            root.deselect()
            root.cursorPosition = root.text.length
        }
    }

    function stepFromButton(delta) {
        if (!root.activeFocus)
            root.forceActiveFocus(Qt.OtherFocusReason)
        root.step(delta)
    }

    text: editing ? editText : sourceText
    color: editing ? Theme.editing : dimmed ? Theme.textDim : Theme.text
    selectionColor: Theme.editing
    selectedTextColor: Theme.background
    leftPadding: Theme.cellPadding + (spinButtons ? spinWidth : 0)
    rightPadding: Theme.cellPadding + Theme.calcZone
    font.family: Theme.monoFont
    horizontalAlignment: TextInput.AlignRight
    selectByMouse: false
    inputMethodHints: Qt.ImhDigitsOnly

    onTextChanged: Qt.callLater(root.applySelection)
    onSectionChanged: Qt.callLater(root.applySelection)
    onModeChanged: Qt.callLater(root.applySelection)
    onReleased: Qt.callLater(root.applySelection)

    // focusReason is already set when this runs (the focus event comes first).
    onActiveFocusChanged: {
        if (activeFocus) {
            root.editing = false
            root.calcFresh = true
            if (root.focusReason === Qt.TabFocusReason)
                root.enterSection(root.sectionCount() - 1)
            else if (root.focusReason === Qt.BacktabFocusReason)
                root.enterSection(0)
            // A mouse press has already chosen the mode in onPressed.
            root.focusGained()
            Qt.callLater(root.applySelection)
        } else {
            root.commit()
            root.mode = ""
        }
    }

    // A click to the right of the last digit chooses calculator mode; a click
    // on (or left of) the digits chooses the section under the mouse.
    onPressed: function (event) {
        const endX = root.leftPadding + root.positionToRectangle(root.text.length).x
        if (event.x > endX) {
            root.enterCalc()
        } else {
            const c = root.positionAt(event.x, event.y, TextInput.CursorOnCharacter)
            root.enterSection((root.text.slice(c + 1).match(/:/g) || []).length)
        }
    }

    // Handle every key ourselves so the TextInput never edits the text directly.
    Keys.onPressed: function (event) {
        const inSection = root.mode === "section"
        const backward = event.key === Qt.Key_Backtab
                      || (event.key === Qt.Key_Tab && (event.modifiers & Qt.ShiftModifier))
        switch (event.key) {
        case Qt.Key_Tab:
        case Qt.Key_Backtab:
            if (inSection && !backward && root.section > 0)
                root.enterSection(root.section - 1)
            else if (inSection && backward && root.section < root.sectionCount() - 1)
                root.enterSection(root.section + 1)
            else
                root.tabbedOut(!backward) // the field commits when it loses focus
            break
        case Qt.Key_Return:
        case Qt.Key_Enter:
            root.commit()
            break
        case Qt.Key_Escape:
            root.cancel()
            root.focus = false
            break
        case Qt.Key_Backspace:
            if (inSection)
                root.backspaceSection()
            else
                root.backspace()
            break
        case Qt.Key_Delete:
            if (inSection)
                root.clearSection()
            else
                root.clear()
            break
        case Qt.Key_Up:
            root.step(1)
            break
        case Qt.Key_Down:
            root.step(-1)
            break
        case Qt.Key_Left:
            root.enterSection(inSection ? root.section + 1 : 0)
            break
        case Qt.Key_Right:
            if (inSection && root.section > 0)
                root.enterSection(root.section - 1)
            else
                root.enterCalc()
            break
        default:
            if (/^[0-9]$/.test(event.text)) {
                if (inSection)
                    root.typeInSection(event.text)
                else
                    root.pushDigit(event.text)
            }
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
