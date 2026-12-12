import QtQuick
import QtQuick.Controls
import Backtimer

MenuBar {
    id: root

    required property ShowClock clock
    required property FileActions fileActions
    required property RundownView view

    signal quitRequested()
    signal preferencesRequested()
    signal helpRequested()

    Menu {
        title: qsTr("&File")

        Action {
            text: qsTr("&New")
            shortcut: StandardKey.New
            onTriggered: root.fileActions.newShow()
        }
        Action {
            text: qsTr("&Open…")
            shortcut: StandardKey.Open
            onTriggered: root.fileActions.openShow()
        }
        Action {
            text: qsTr("&Save")
            shortcut: StandardKey.Save
            onTriggered: root.fileActions.save()
        }
        Action {
            text: qsTr("Save &As…")
            shortcut: StandardKey.SaveAs
            onTriggered: root.fileActions.saveAs()
        }
        MenuSeparator {}
        Action {
            text: qsTr("&Quit")
            shortcut: StandardKey.Quit
            onTriggered: root.quitRequested()
        }
    }

    Menu {
        title: qsTr("&Edit")

        Action {
            text: qsTr("&Add Item at End")
            shortcut: "Ctrl+Return"
            onTriggered: root.view.addItem()
        }
        Action {
            text: qsTr("&Insert Item Above")
            shortcut: "Ctrl+Shift+Return"
            onTriggered: root.view.insertItem()
        }
        Action {
            text: qsTr("&Delete Item")
            onTriggered: root.view.deleteItem()
        }
        MenuSeparator {}
        Action {
            text: qsTr("Move &Up")
            shortcut: "Ctrl+Up"
            onTriggered: root.view.moveUp()
        }
        Action {
            text: qsTr("Move &Down")
            shortcut: "Ctrl+Down"
            onTriggered: root.view.moveDown()
        }
        MenuSeparator {}
        Action {
            text: qsTr("&Renumber Items")
            onTriggered: root.view.renumber()
        }
        MenuSeparator {}
        Action {
            text: qsTr("&Preferences…")
            shortcut: StandardKey.Preferences
            onTriggered: root.preferencesRequested()
        }
    }

    Menu {
        title: qsTr("&Show")

        Action {
            text: root.clock.running ? qsTr("S&top") : qsTr("&Start")
            shortcut: "F5"
            onTriggered: root.clock.toggle(root.view.selectedRow)
        }
        Action {
            text: qsTr("&Backup")
            shortcut: "F6"
            enabled: root.clock.running
            onTriggered: root.clock.backup()
        }
        Action {
            text: qsTr("&Next Item")
            shortcut: "F7"
            enabled: root.clock.running
            onTriggered: root.clock.next()
        }
    }

    Menu {
        title: qsTr("&Help")

        Action {
            text: qsTr("Backtimer &Help")
            shortcut: StandardKey.HelpContents
            onTriggered: root.helpRequested()
        }
    }
}
