import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

ApplicationWindow {
    id: window

    property bool closeConfirmed: false

    width: 1280
    height: 720
    minimumWidth: 1080
    minimumHeight: 620
    visible: true
    color: Theme.background
    title: qsTr("Backtimer — %1%2").arg(showRundown.fileName).arg(showRundown.modified ? "*" : "")

    Rundown {
        id: showRundown
    }

    ShowClock {
        id: showClock
        rundown: showRundown
    }

    FileActions {
        id: fileActions
        rundown: showRundown
        onQuitConfirmed: {
            window.closeConfirmed = true
            window.close()
        }
    }

    menuBar: AppMenuBar {
        clock: showClock
        fileActions: fileActions
        view: rundownView
        transport: transportBar
        onQuitRequested: window.close()
        onPreferencesRequested: {
            preferencesLoader.active = true
            preferencesLoader.item.showPreferences()
        }
        onHelpRequested: {
            helpLoader.active = true
            helpLoader.item.showHelp()
        }
    }

    // Preferences and Help are only built the first time they're opened, so
    // they cost nothing at start-up; after that they're kept (and reopen fast).
    Loader {
        id: preferencesLoader
        active: false
        sourceComponent: PreferencesWindow {
            clock: showClock
        }
    }

    Loader {
        id: helpLoader
        active: false
        sourceComponent: HelpWindow {}
    }

    onClosing: function (close) {
        if (!window.closeConfirmed)
            SessionLog.action(qsTr("Quit requested"))
        if (showRundown.modified && !window.closeConfirmed) {
            close.accepted = false
            fileActions.requestQuit()
            return
        }
        // Really closing: a restart (style change) reopens this rundown.
        AppStyle.reopenPath = showRundown.filePath
    }

    // Preferences > General > Restart: quit the usual way, then main() restarts.
    Connections {
        target: AppStyle
        function onRestartAsked() {
            window.close()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        BigTimerPanel {
            id: bigTimerPanel
            Layout.fillWidth: true
            rundown: showRundown
            clock: showClock
            // Tab order: show start, show end, then each row's number,
            // description and length, row by row, wrapping round.
            onTimingTabbedOut: forward => {
                if (!rundownView.enterRows(forward))
                    bigTimerPanel.enterTiming(forward)
            }
        }

        CurrentItemBar {
            Layout.fillWidth: true
            clock: showClock
        }

        RundownView {
            id: rundownView
            Layout.fillWidth: true
            Layout.fillHeight: true
            rundown: showRundown
            clock: showClock
            onRowsTabbedOut: forward => bigTimerPanel.enterTiming(forward)
        }

        TransportBar {
            id: transportBar
            Layout.fillWidth: true
            clock: showClock
            view: rundownView
        }
    }

    // Optional: open a rundown passed on the command line
    Component.onCompleted: {
        const args = Qt.application.arguments
        if (args.length > 1)
            fileActions.openPath(args[args.length - 1])
    }
}
