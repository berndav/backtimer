import QtQuick
import QtQuick.Controls
import Backtimer

// Hover hint used everywhere instead of the attached ToolTip. Its wording and
// look come from Tooltips.qml. Show it with `show: someControl.hovered`; it
// sits centred above its parent (set y to put it elsewhere).
//
// The colours are set here because a ToolTip takes its palette from the
// system's tool-tip palette, not the app palette set in main.cpp (which made
// the text dark grey on macOS).
ToolTip {
    id: root

    property bool show: false

    visible: Preferences.showTooltips && root.show && root.text.length > 0
    delay: Tooltips.delay
    font.pixelSize: Tooltips.fontSize
    palette.toolTipBase: Tooltips.background
    palette.toolTipText: Tooltips.textColor
    width: Math.min(root.implicitWidth, Tooltips.maxWidth)
    x: parent ? Math.round((parent.width - root.width) / 2) : 0
    y: -root.implicitHeight - 4
}
