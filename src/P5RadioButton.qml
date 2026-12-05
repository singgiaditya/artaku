import QtQuick
import QtQuick.Controls

RadioButton {
    id: rb
    required property var tokens

    font.pixelSize: 13
    font.bold: checked

    indicator: Rectangle {
        implicitWidth: 20
        implicitHeight: 20
        x: rb.leftPadding
        y: parent.height / 2 - height / 2
        radius: rb.tokens.radiusChip
        color: rb.tokens.bgSurfaceElevated
        border.color: rb.checked ? rb.tokens.accentPrimary : rb.tokens.borderHard
        border.width: 2
        rotation: rb.checked ? -6 : 0

        Rectangle {
            width: 10
            height: 10
            anchors.centerIn: parent
            radius: rb.tokens.radiusChip
            color: rb.tokens.accentPrimary
            visible: rb.checked
        }
    }

    contentItem: Text {
        text: rb.text
        font: rb.font
        color: rb.checked ? rb.tokens.inkPrimary : rb.tokens.inkMuted
        verticalAlignment: Text.AlignVCenter
        leftPadding: rb.indicator.width + rb.spacing
    }
}
