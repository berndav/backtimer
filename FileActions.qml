import QtCore
import QtQuick
import QtQuick.Dialogs
import Backtimer

// File dialogs plus the "unsaved changes" guard for New / Open / Quit.
Item {
    id: root

    required property Rundown rundown
    property string pendingAction: ""
    property string pendingPath: ""     // for "openPath"

    signal quitConfirmed()

    function newShow() { guard("new") }
    function openShow() { guard("open") }
    // A file from Finder (double-click, Dock, Open With): asks about unsaved changes first.
    function openRequested(path) {
        root.pendingPath = path
        guard("openPath")
    }
    function requestQuit() { guard("quit") }
    function saveAs() { saveAsDialog.open() }

    function save() {
        if (!root.rundown.hasFile) {
            saveAsDialog.open()
            return
        }
        if (root.rundown.save())
            continuePending()
        else
            showError()
    }

    function openPath(path) {
        if (!root.rundown.loadFile(path))
            showError()
        else
            showWarning()
    }

    // A file that loaded but needs a word (e.g. saved by a newer Backtimer).
    function showWarning() {
        if (root.rundown.loadWarning.length > 0) {
            errorDialog.text = root.rundown.loadWarning
            errorDialog.open()
        }
    }

    function guard(action) {
        if (root.rundown.modified) {
            root.pendingAction = action
            SessionLog.event(qsTr("Unsaved changes in %1: asking before %2").arg(root.rundown.fileName).arg(action))
            unsavedDialog.open()
        } else {
            perform(action)
        }
    }

    function perform(action) {
        root.pendingAction = ""
        switch (action) {
        case "new":
            root.rundown.newShow()
            break
        case "open":
            openDialog.open()
            break
        case "openPath":
            root.openPath(root.pendingPath)
            break
        case "quit":
            root.quitConfirmed()
            break
        }
    }

    function continuePending() {
        if (root.pendingAction !== "")
            perform(root.pendingAction)
    }

    // Folder of the last file opened or saved through a dialog, saved across
    // runs. Both dialogs start there if Preferences.openInLastFolder is on;
    // otherwise (or before the first use) in Preferences.defaultFolder, or
    // ~/Documents/Backtimer if that isn't set.
    Settings {
        id: fileSettings
        category: "files"
        property url lastFolder
    }

    readonly property url startFolder: Preferences.openInLastFolder && fileSettings.lastFolder.toString().length > 0
                                       ? fileSettings.lastFolder
                                       : Preferences.defaultFolder.toString().length > 0
                                         ? Preferences.defaultFolder
                                         : Preferences.appFolder

    function rememberFolder(fileUrl) {
        const s = fileUrl.toString()
        fileSettings.lastFolder = s.substring(0, s.lastIndexOf("/"))
    }

    function showError() {
        // The error itself is already in the log (RundownModel::setError).
        errorDialog.text = root.rundown.lastError
        errorDialog.open()
    }

    FileDialog {
        id: openDialog
        title: qsTr("Open Rundown")
        fileMode: FileDialog.OpenFile
        // .xml: rundowns saved before the .rundown extension (same contents).
        nameFilters: [qsTr("Backtimer rundowns (*.rundown *.xml)"), qsTr("All files (*)")]
        currentFolder: root.startFolder
        onRejected: SessionLog.action(qsTr("Open: cancelled"))
        onAccepted: {
            if (root.rundown.load(selectedFile)) {
                root.rememberFolder(selectedFile)
                root.showWarning()
            }
            else
                root.showError()
        }
    }

    FileDialog {
        id: saveAsDialog
        title: qsTr("Save Rundown As")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "rundown"
        nameFilters: [qsTr("Backtimer rundown (*.rundown)")]
        currentFolder: root.startFolder
        onAccepted: {
            if (root.rundown.saveAs(selectedFile)) {
                root.rememberFolder(selectedFile)
                root.continuePending()
            } else {
                root.pendingAction = ""
                root.showError()
            }
        }
        onRejected: {
            SessionLog.action(qsTr("Save As: cancelled"))
            root.pendingAction = ""
        }
    }

    MessageDialog {
        id: unsavedDialog
        title: qsTr("Unsaved Changes")
        text: qsTr("“%1” has unsaved changes.").arg(root.rundown.fileName)
        informativeText: qsTr("Do you want to save them first?")
        buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel
        onButtonClicked: function (button, role) {
            switch (button) {
            case MessageDialog.Save:
                SessionLog.action(qsTr("Unsaved changes: Save"))
                root.save()
                break
            case MessageDialog.Discard:
                SessionLog.action(qsTr("Unsaved changes: Discard"))
                root.perform(root.pendingAction)
                break
            default:
                SessionLog.action(qsTr("Unsaved changes: Cancel"))
                root.pendingAction = ""
            }
        }
    }

    MessageDialog {
        id: errorDialog
        title: qsTr("Backtimer")
        buttons: MessageDialog.Ok
    }
}
