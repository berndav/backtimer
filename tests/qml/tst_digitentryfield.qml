import QtQuick
import QtQuick.Controls
import QtTest
import Backtimer

// Mouse and keyboard behaviour of DigitEntryField (see CLAUDE.md, Time entry).
// Run by ctest (tst_digitentryfield) with qmltestrunner; CMake copies
// DigitEntryField.qml and Theme.qml into a small Backtimer module for it.

Item {
    width: 400; height: 200
    DigitEntryField {
        id: f
        x: 20; y: 20; width: 200; height: 40
        sourceText: "18:30:00"
        minDigits: 6
        font.pixelSize: 26
        horizontalAlignment: TextInput.AlignHCenter
        property string last: ""
        onCommitted: v => last = v
    }
    DigitEntryField {
        id: len
        x: 20; y: 100; width: 120; height: 30
        sourceText: "02:30"
        sideSpinner: true
        property string last: ""
        onCommitted: v => last = v
    }
    TestCase {
        name: "DigitEntryField"
        when: windowShown
        function xOf(field, i) { return field.leftPadding + field.positionToRectangle(i).x + 3 }
        function init() { f.focus = false; len.focus = false; f.last = ""; len.last = ""; wait(50) }

        function test_singleClickOverwritesToTheEnd() {
            mouseClick(f, xOf(f, 3), f.height / 2)          // on the 3 of 30
            wait(400)
            compare(f.mode, "overwrite")
            compare(f.selectionStart, 3); compare(f.selectionEnd, 4) // the digit to replace
            for (const k of [Qt.Key_4, Qt.Key_5, Qt.Key_1, Qt.Key_2, Qt.Key_9])
                keyClick(k)                                   // the 9 falls off the end
            compare(f.text, "18:45:12")
            keyClick(Qt.Key_Return)
            compare(f.last, "18:45:12")
            verify(!f.activeFocus)
        }

        function test_singleClickOnSeconds() {
            mouseClick(len, xOf(len, 4), len.height / 2)      // last digit of 02:30
            wait(400)
            keyClick(Qt.Key_7)
            compare(len.text, "02:37")
            keyClick(Qt.Key_8)                                // past the end: ignored
            compare(len.text, "02:37")
        }

        function test_doubleClickPart() {
            mouseClick(f, xOf(f, 0), f.height / 2); wait(60)
            mouseClick(f, xOf(f, 0), f.height / 2)
            wait(400)
            compare(f.mode, "section"); compare(f.section, 2)
            keyClick(Qt.Key_9)
            compare(f.text, "09:30:00")     // the first digit replaces the part: 18 -> 09
            keyClick(Qt.Key_5)
            compare(f.text, "95:30:00")     // then digits push in from the right
        }

        function test_tooltipNeverOverField() {
            f.tipText = "help"
            mouseMove(f, f.width / 2, f.height / 2)
            const tip = f.data.find(c => c instanceof ToolTip) // a popup, so not in children
            verify(tip)
            tryVerify(() => tip.opened, 3000)
            verify(tip.y + tip.height <= 0 || tip.y >= f.height, "tooltip overlaps the field")
            compare(tip.contentItem.color, Theme.text)        // light text, not the system's tooltip colour
            mouseClick(f, xOf(f, 3), f.height / 2)          // editing: tooltip goes away
            tryVerify(() => !tip.visible, 2000)
            Preferences.showTooltips = false
            f.focus = false
            mouseMove(f, f.width / 2 + 1, f.height / 2)
            wait(1200)
            verify(!tip.visible)
            Preferences.showTooltips = true
            f.tipText = ""
        }

        function test_tripleClickWhole() {
            mouseClick(f, xOf(f, 4), f.height / 2); wait(60)
            mouseClick(f, xOf(f, 4), f.height / 2); wait(60)
            mouseClick(f, xOf(f, 4), f.height / 2)
            wait(400)
            compare(f.mode, "all")
            for (const k of [Qt.Key_1, Qt.Key_Period, Qt.Key_3, Qt.Key_0]) keyClick(k)
            compare(f.text, "00:01:30")
        }
    }
}
