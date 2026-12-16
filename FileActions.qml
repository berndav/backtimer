import QtCore
import QtQuick
import QtQuick.Dialogs
import Backtimer

// File dialogs plus the "unsaved changes" guard for New / Open / Quit.
Item {
    id: root

    required property Rundown rundown
    property string pendingAction: ""

    signal quitConfirmed()

    function newShow() { guard("new") }
    function openShow() { guard("open") }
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
    }

    function guard(action) {
        if (root.rundown.modified) {
            root.pendingAction = action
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
    // Documents if that isn't set.
    Settings {
        id: fileSettings
        category: "files"
        property url lastFolder
    }

    readonly property url startFolder: Preferences.openInLastFolder && fileSettings.lastFolder.toString().length > 0
                                       ? fileSettings.lastFolder
                                       : Preferences.defaultFolder.toString().length > 0
                                         ? Preferences.defaultFolder
                                         : StandardPaths.writableLocation(StandardPaths.DocumentsLocation)

    function rememberFolder(fileUrl) {
        const s = fileUrl.toString()
        fileSettings.lastFolder = s.substring(0, s.lastIndexOf("/"))
    }

    function showError() {
        errorDialog.text = root.rundown.lastError
        errorDialog.open()
    }

    FileDialog {
        id: openDialog
        title: qsTr("Open Rundown")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Rundown XML (*.xml)"), qsTr("All files (*)")]
        currentFolder: root.startFolder
        onAccepted: {
            if (root.rundown.load(selectedFile))
                root.rememberFolder(selectedFile)
            else
                root.showError()
        }
    }

    FileDialog {
        id: saveAsDialog
        title: qsTr("Save Rundown As")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "xml"
        nameFilters: [qsTr("Rundown XML (*.xml)"), qsTr("All files (*)")]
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
        onRejected: root.pendingAction = ""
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
                root.save()
                break
            case MessageDialog.Discard:
                root.perform(root.pendingAction)
                break
            default:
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
