pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Backtimer

// Time entry (hh:mm:ss or mm:ss). How the field is entered sets the mode:
//
// WHOLE FIELD (Tab or Shift+Tab in, or triple-click). The whole value is
// highlighted and digits enter calculator style: the first digit replaces
// the value and each digit enters at the right, pushing earlier digits left
// across the colons (1, 1, 0 -> 00:01, 00:11, 01:10). "." closes the part
// being typed and moves it one place left; typing continues in the seconds
// (1 . 3 0 -> 01:30; 1 . . -> 1:00:00). Backspace removes the last digit
// typed (or the last "."), Delete clears to zero.
//
// OVERWRITE (single click). Editing starts at the click: each digit replaces
// the digit under the cursor (shown highlighted) and moves right, skipping
// colons, and stops after the last seconds digit. Backspace moves left and
// zeroes that digit, Delete zeroes the digit under the cursor. Left/Right move
// the cursor; "." jumps to the next part.
//
// PART (double-click on hh, mm or ss). Only that part changes: the first
// digit replaces it (18, type 9 -> 09), then each digit enters at its right
// and pushes its first digit out (type 5 -> 95). Backspace shifts it right, Delete sets it to 00. Left/Right or "."
// move to the neighbouring part.
//
// Everywhere: Up/Down and the mouse wheel (only while the field has focus, so
// scrolling the list can't change a value) step the part being edited, or
// defaultSection, carrying into the next part. Tab / Shift+Tab leave the
// field. Overflowing parts are normalised on commit by the model (00:70 ->
// 01:10). Changes are uncommitted (blue) until Enter or focus out; Esc
// cancels. Enter and Esc both leave the field.
//
// Arrows: sideSpinner puts ▲▼ on the right that step the seconds (rundown
// lengths); sectionSpinners puts ▲ above and ▼ below each part (show
// start/end; the caller leaves spinHeight of room above and below).
TextField {
    id: root

    property string sourceText          // committed value from the model
    property int minDigits: 4           // 4 = mm:ss, 6 = hh:mm:ss
    property int maxDigits: 6
    property bool dimmed: false
    property color textColor: dimmed ? Theme.textDim : Theme.text

    property bool wrapDay: false        // true for clock times: step around midnight
    property int defaultSection: 0      // for Up/Down and the wheel when no part is chosen: 0 = ss, 1 = mm, 2 = hh
    property bool sideSpinner: false    // ▲▼ on the right, stepping the seconds
    property bool sideSpinnerVisible: sideSpinner
    property bool sectionSpinners: false // ▲ above and ▼ below each part

    // "" (not focused), "all", "overwrite" or "section"
    property string mode: ""
    property int section: 0             // part mode: counted from the right, 0 = ss, 1 = mm, 2 = hh
    property int cursorPos: 0           // overwrite mode: index of the character to replace

    property bool editing: false
    property string editText: ""        // uncommitted value shown while editing
    property var parts: [""]            // whole-field mode: digits typed per part ("." starts a new one)
    property bool calcFresh: true       // whole-field mode: next digit replaces the value
    property bool sectionFresh: true    // part mode: next digit replaces the (highlighted) part

    readonly property int spinWidth: Theme.lengthInset
    readonly property int spinHeight: 13

    // Help shown on hover (if Preferences.showTooltips). Never while the
    // field is being edited, and never over the field: above it, or below if
    // there's no room above (outside the ▲▼ part arrows either way).
    property string tipText

    signal committed(string entered)
    signal focusGained()
    signal tabbedOut(bool forward)      // Tab or Shift+Tab: on to the next / previous field

    // Focus this field as if tabbed into (whole field highlighted).
    function enter(forward) {
        if (root.activeFocus)
            root.enterAll()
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

    function enterAll() {
        root.mode = "all"
        root.calcFresh = true
        Qt.callLater(root.applySelection)
    }

    function enterSection(index) {
        root.section = Math.max(0, Math.min(root.sectionCount() - 1, index))
        root.mode = "section"
        root.sectionFresh = true
        Qt.callLater(root.applySelection)
    }

    function enterOverwrite(pos) {
        root.mode = "overwrite"
        root.cursorPos = root.skipColon(Math.max(0, Math.min(root.text.length, pos)))
        Qt.callLater(root.applySelection)
    }

    // The part under character position pos (counted from the right).
    function sectionAt(pos) {
        let c = Math.min(pos, root.text.length - 1)
        if (root.text[c] === ":")
            c -= 1
        return (root.text.slice(c + 1).match(/:/g) || []).length
    }

    // The part Up/Down and the wheel step.
    function currentSection() {
        if (root.mode === "section")
            return root.section
        if (root.mode === "overwrite")
            return root.sectionAt(root.cursorPos)
        return root.defaultSection
    }

    // Character range [first, last) of a part, counted from the right.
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

    // ---- whole-field (calculator) mode

    // Digits for the typed parts: every closed part is at least two digits.
    function flatten(p) {
        if (p.length === 1)
            return p[0]
        return p.slice(0, -1).map(s => s.padStart(2, "0")).join("") + p[p.length - 1].padStart(2, "0")
    }

    function setParts(p) {
        const flat = root.flatten(p).replace(/^0+/, "")
        if (flat.length > root.maxDigits)
            return // too long: ignore the key
        root.parts = p
        root.calcFresh = false
        root.setEdit(root.format(flat))
        Qt.callLater(root.applySelection)
    }

    function calcDigit(d) {
        const p = root.calcFresh ? [""] : root.parts.slice()
        p[p.length - 1] += d
        root.setParts(p)
    }

    function calcPoint() {
        const p = root.calcFresh ? [""] : root.parts.slice()
        p.push("")
        root.setParts(p)
    }

    function calcBackspace() {
        if (root.calcFresh) {
            root.setParts([root.text.replace(/\D/g, "").replace(/^0+/, "").slice(0, -1)])
            return
        }
        const p = root.parts.slice()
        if (p[p.length - 1].length > 0)
            p[p.length - 1] = p[p.length - 1].slice(0, -1)
        else if (p.length > 1)
            p.pop() // undo the "."
        root.setParts(p)
    }

    // ---- overwrite mode

    // Moves pos off a colon onto the next digit.
    function skipColon(pos) {
        return root.text[pos] === ":" ? pos + 1 : pos
    }

    function overwriteDigit(d) {
        const c = root.skipColon(root.cursorPos)
        if (c >= root.text.length)
            return // stops after the seconds
        root.setEdit(root.text.slice(0, c) + d + root.text.slice(c + 1))
        root.cursorPos = root.skipColon(c + 1)
        Qt.callLater(root.applySelection)
    }

    function overwriteBackspace() {
        let c = root.cursorPos - 1
        if (root.text[c] === ":")
            c -= 1
        if (c < 0)
            return
        root.setEdit(root.text.slice(0, c) + "0" + root.text.slice(c + 1))
        root.cursorPos = c
        Qt.callLater(root.applySelection)
    }

    function overwriteDelete() {
        const c = root.skipColon(root.cursorPos)
        if (c >= root.text.length)
            return
        root.setEdit(root.text.slice(0, c) + "0" + root.text.slice(c + 1))
    }

    function overwriteMove(delta) {
        let c = root.cursorPos + delta
        if (root.text[c] === ":")
            c += delta
        root.cursorPos = Math.max(0, Math.min(root.text.length, c))
        Qt.callLater(root.applySelection)
    }

    function overwriteNextPart() {
        const next = root.text.indexOf(":", root.cursorPos)
        if (next >= 0)
            root.enterOverwrite(next + 1)
    }

    // ---- part mode

    function sectionParts() {
        const parts = root.text.split(":")
        return { parts: parts, k: parts.length - 1 - root.section }
    }

    function typeInSection(d: string) {
        const p = sectionParts()
        if (p.k < 0)
            return
        // The first digit replaces the highlighted part (it starts from 00);
        // later ones push in from the right.
        const base = root.sectionFresh ? "00" : p.parts[p.k].padStart(2, "0")
        p.parts[p.k] = (base + d).slice(-2)
        root.sectionFresh = false
        root.setEdit(p.parts.join(":"))
    }

    function backspaceSection() {
        const p = sectionParts()
        if (p.k < 0)
            return
        p.parts[p.k] = ("0" + p.parts[p.k].padStart(2, "0")).slice(0, 2)
        root.sectionFresh = false
        root.setEdit(p.parts.join(":"))
    }

    function clearSection() {
        const p = sectionParts()
        if (p.k < 0)
            return
        p.parts[p.k] = "00"
        root.sectionFresh = false
        root.setEdit(p.parts.join(":"))
    }

    // ---- stepping (arrows, Up/Down, wheel)

    // Steps part `index` (0 = ss) by delta, carrying, and leaves that part
    // highlighted.
    function step(delta, index) {
        const day = 24 * 3600
        let secs = secondsOf(root.text) + delta * Math.pow(60, index)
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
        root.enterSection(index)
    }

    function stepFromButton(delta, index) {
        if (!root.activeFocus)
            root.forceActiveFocus(Qt.OtherFocusReason)
        root.step(delta, index)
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

    // Shows the mode: the whole value, the part, or the digit to be
    // overwritten as the text selection. Called later because the TextInput's
    // own mouse handling moves the cursor (clearing any selection) after our
    // handlers run.
    function applySelection() {
        if (!root.activeFocus) {
            root.cursorPosition = root.text.length
            return
        }
        switch (root.mode) {
        case "all":
            if (root.calcFresh) {
                root.selectAll()
            } else {
                root.deselect()
                root.cursorPosition = root.text.length
            }
            break
        case "section": {
            const range = root.sectionRange(root.section)
            if (range)
                root.select(range.first, range.last)
            break
        }
        case "overwrite": {
            root.cursorPos = Math.min(root.cursorPos, root.text.length)
            const c = root.skipColon(root.cursorPos)
            if (c < root.text.length) {
                root.select(c, c + 1)
            } else {
                root.deselect()
                root.cursorPosition = root.text.length
            }
            break
        }
        default:
            root.deselect()
            root.cursorPosition = root.text.length
        }
    }

    text: editing ? editText : sourceText
    color: editing ? Theme.editing : textColor
    selectionColor: Theme.editing
    selectedTextColor: Theme.background
    leftPadding: Theme.cellPadding
    rightPadding: Theme.cellPadding + (sideSpinner ? spinWidth : 0)
    font.family: Theme.monoFont
    horizontalAlignment: TextInput.AlignRight
    selectByMouse: false
    inputMethodHints: Qt.ImhDigitsOnly

    onTextChanged: Qt.callLater(root.applySelection)
    onModeChanged: Qt.callLater(root.applySelection)
    onReleased: Qt.callLater(root.applySelection)

    // focusReason is already set when this runs (the focus event comes first).
    onActiveFocusChanged: {
        if (activeFocus) {
            root.editing = false
            root.calcFresh = true
            if (root.focusReason === Qt.TabFocusReason || root.focusReason === Qt.BacktabFocusReason)
                root.enterAll()
            // A click chooses the mode in the TapHandler.
            root.focusGained()
            Qt.callLater(root.applySelection)
        } else {
            root.commit()
            root.mode = ""
        }
    }

    // One click: overwrite from the clicked digit; two: that part; three: the
    // whole field. The digit comes from the click point, not cursorPosition:
    // the focus change has already moved the cursor to the end by now. Clicks
    // are counted here (TapHandler.tapCount stays at 1 on a TextField).
    TapHandler {
        id: taps
        property int count: 0
        property real lastTime: 0
        property real lastX: 0
        acceptedButtons: Qt.LeftButton
        onTapped: function (eventPoint) {
            const now = Date.now()
            const x = eventPoint.position.x
            taps.count = now - taps.lastTime <= Qt.styleHints.mouseDoubleClickInterval
                         && Math.abs(x - taps.lastX) <= Qt.styleHints.mouseDoubleClickDistance
                         ? taps.count + 1 : 1
            taps.lastTime = now
            taps.lastX = x

            const pos = root.positionAt(x, eventPoint.position.y, TextInput.CursorOnCharacter)
            if (taps.count >= 3)
                root.enterAll()
            else if (taps.count === 2)
                root.enterSection(root.sectionAt(pos))
            else
                root.enterOverwrite(pos)
        }
    }

    // Handle every key ourselves so the TextInput never edits the text directly.
    Keys.onPressed: function (event) {
        const backward = event.key === Qt.Key_Backtab
                      || (event.key === Qt.Key_Tab && (event.modifiers & Qt.ShiftModifier))
        switch (event.key) {
        case Qt.Key_Tab:
        case Qt.Key_Backtab:
            root.tabbedOut(!backward) // the field commits when it loses focus
            break
        case Qt.Key_Return:
        case Qt.Key_Enter:
            // Commit and leave the field, clearing the highlight (like Esc).
            root.commit()
            root.focus = false
            break
        case Qt.Key_Escape:
            root.cancel()
            root.focus = false
            break
        case Qt.Key_Backspace:
            if (root.mode === "section")
                root.backspaceSection()
            else if (root.mode === "overwrite")
                root.overwriteBackspace()
            else
                root.calcBackspace()
            break
        case Qt.Key_Delete:
            if (root.mode === "section")
                root.clearSection()
            else if (root.mode === "overwrite")
                root.overwriteDelete()
            else
                root.setParts([""])
            break
        case Qt.Key_Up:
            root.step(1, root.currentSection())
            break
        case Qt.Key_Down:
            root.step(-1, root.currentSection())
            break
        case Qt.Key_Left:
            if (root.mode === "section")
                root.enterSection(root.section + 1)
            else if (root.mode === "overwrite")
                root.overwriteMove(-1)
            else
                root.enterOverwrite(root.text.length - 1)
            break
        case Qt.Key_Right:
            if (root.mode === "section")
                root.enterSection(root.section - 1)
            else if (root.mode === "overwrite")
                root.overwriteMove(1)
            break
        default:
            if (/^[0-9]$/.test(event.text)) {
                if (root.mode === "section")
                    root.typeInSection(event.text)
                else if (root.mode === "overwrite")
                    root.overwriteDigit(event.text)
                else
                    root.calcDigit(event.text)
            } else if (event.text === ".") {
                if (root.mode === "section")
                    root.enterSection(root.section - 1)
                else if (root.mode === "overwrite")
                    root.overwriteNextPart()
                else
                    root.calcPoint()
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
                root.step(dir, root.currentSection())
                accumulated -= dir * 120
            }
        }
    }

    Hint {
        id: tip
        readonly property int clearance: (root.sectionSpinners ? root.spinHeight + 1 : 0) + 4
        // Room above the field in the window (re-read whenever it's shown).
        readonly property bool fitsAbove: tip.visible
                                          && root.mapToItem(null, 0, 0).y - tip.clearance - tip.implicitHeight >= 4
        show: root.hovered && !root.activeFocus
        text: root.tipText
        y: tip.fitsAbove ? -tip.clearance - tip.implicitHeight : root.height + tip.clearance
    }

    component SpinButton: Button {
        property int delta
        property int part
        padding: 0
        flat: true
        autoRepeat: true
        focusPolicy: Qt.NoFocus
        text: delta > 0 ? "▲" : "▼"
        font.pixelSize: 8
        palette.buttonText: Theme.textDim
    }

    // ▲▼ on the right: step the seconds.
    Column {
        visible: root.sideSpinner && root.sideSpinnerVisible
        anchors.right: parent.right
        anchors.rightMargin: 2
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: [1, -1]

            delegate: SpinButton {
                required property int modelData
                width: root.spinWidth
                height: Math.min(14, (root.height - 4) / 2)
                delta: modelData
                part: 0
                onClicked: root.stepFromButton(delta, part)
            }
        }
    }

    // ▲ above and ▼ below each part, outside the field.
    Repeater {
        model: root.sectionSpinners ? root.sectionCount() * 2 : 0

        delegate: SpinButton {
            id: partButton
            required property int index
            delta: partButton.index % 2 === 0 ? 1 : -1
            part: Math.floor(partButton.index / 2)
            // Over the part's digits; re-evaluated when the text or size changes.
            readonly property var partRange: root.text.length > 0 && root.width > 0 ? root.sectionRange(part) : null
            readonly property real partLeft: partRange ? root.leftPadding + root.positionToRectangle(partRange.first).x : 0
            readonly property real partRight: partRange ? root.leftPadding + root.positionToRectangle(partRange.last).x : 0
            x: partButton.partLeft
            width: partButton.partRight - partButton.partLeft
            y: partButton.delta > 0 ? -root.spinHeight - 1 : root.height + 1
            height: root.spinHeight
            onClicked: root.stepFromButton(delta, part)
        }
    }
}
