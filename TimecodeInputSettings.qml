import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Backtimer

// Timecode input choice for PreferencesWindow: kind of input, device and,
// where the device has several, which channel or connector.
GridLayout {
    id: root

    required property TimecodeReader reader

    readonly property var currentDevice: deviceBox.currentIndex >= 0
                                         ? root.reader.devices[deviceBox.currentIndex] : null
    readonly property var channelNames: root.currentDevice ? root.currentDevice.channels : []

    columns: 3
    columnSpacing: 12
    rowSpacing: 8

    Label {
        text: qsTr("Input")
    }

    ComboBox {
        id: typeBox
        Layout.preferredWidth: 320
        textRole: "text"
        valueRole: "value"
        model: root.reader.inputTypes
        // count makes this re-run once the model is loaded (indexOfValue() alone isn't tracked).
        currentIndex: typeBox.count > 0 ? typeBox.indexOfValue(root.reader.inputType) : -1
        onActivated: root.reader.inputType = typeBox.currentValue
    }

    Item {
        Layout.fillWidth: true
    }

    Label {
        text: qsTr("Device")
    }

    ComboBox {
        id: deviceBox
        Layout.preferredWidth: 320
        enabled: root.reader.devices.length > 0
        textRole: "name"
        valueRole: "id"
        model: root.reader.devices
        displayText: root.reader.devices.length > 0 ? deviceBox.currentText : qsTr("No devices found")
        // A saved device that isn't connected: the first one is used instead.
        currentIndex: {
            if (deviceBox.count === 0)
                return -1
            const i = deviceBox.indexOfValue(root.reader.device)
            return i >= 0 ? i : 0
        }
        onActivated: root.reader.device = deviceBox.currentValue
    }

    Button {
        text: qsTr("Refresh")
        onClicked: root.reader.refreshDevices()
    }

    Label {
        visible: root.channelNames.length > 1
        text: qsTr("Channel")
    }

    ComboBox {
        id: channelBox
        Layout.preferredWidth: 320
        visible: root.channelNames.length > 1
        model: root.channelNames
        currentIndex: channelBox.count > 0 ? Math.min(root.reader.channel, channelBox.count - 1) : -1
        onActivated: root.reader.channel = channelBox.currentIndex
    }

    Item {
        visible: root.channelNames.length > 1
    }

    Label {
        Layout.columnSpan: 3
        Layout.maximumWidth: 520
        wrapMode: Text.Wrap
        font.pixelSize: 12
        visible: text.length > 0
        color: root.reader.inputError.length > 0 ? Theme.over : Theme.textDim
        text: root.reader.inputError.length > 0 ? root.reader.inputError
              : !root.reader.enabled ? qsTr("Used when the time source is Timecode.")
              : root.reader.status === TimecodeReader.Locked ? qsTr("Locked, %1").arg(root.reader.rateText)
              : root.reader.status === TimecodeReader.Freewheel ? qsTr("Signal lost")
              : qsTr("Waiting for timecode…")
    }
}
