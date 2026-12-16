import QtQuick
import QtQuick.Controls
import Backtimer

// Hover hint used everywhere instead of the attached ToolTip, so that:
// - the colours are ours (a ToolTip takes its palette from the system's
//   tool-tip palette, not the app palette set in main.cpp, which made the
//   text dark grey on macOS), and
// - Preferences.showTooltips turns every hint off.
// Show it with `show: someControl.hovered`. It sits centred above its
// parent; set y to put it elsewhere.
ToolTip {
    id: root

    property bool show: false

    visible: Preferences.showTooltips && root.show && root.text.length > 0
    delay: 800
    x: parent ? Math.round((parent.width - root.implicitWidth) / 2) : 0
    y: -root.implicitHeight - 4
    palette.toolTipBase: Theme.header
    palette.toolTipText: Theme.text
}
