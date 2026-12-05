import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: field
    required property var tokens
    required property string label
    default property alias control: slot.data

    spacing: 4

    Label {
        text: field.label.toUpperCase()
        font.pixelSize: 11
        font.bold: true
        font.letterSpacing: 0.8
        color: field.tokens.inkMuted
    }

    ColumnLayout {
        id: slot
        Layout.fillWidth: true
        spacing: 0
    }
}
