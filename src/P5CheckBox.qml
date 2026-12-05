import QtQuick
import QtQuick.Controls

CheckBox {
    id: chk
    required property var tokens

    font.pixelSize: 13
    font.bold: checked

    indicator: Rectangle {
        implicitWidth: 20
        implicitHeight: 20
        x: chk.leftPadding
        y: parent.height / 2 - height / 2
        radius: chk.tokens.radiusChip
        color: chk.checked ? chk.tokens.accentPrimary : chk.tokens.bgSurfaceElevated
        border.color: chk.checked ? chk.tokens.borderHard : chk.tokens.borderSubtle
        border.width: 2

        Text {
            anchors.centerIn: parent
            text: "X"
            font.pixelSize: 12
            font.bold: true
            color: chk.tokens.inkOnAccent
            visible: chk.checked
        }
    }

    contentItem: Text {
        text: chk.text
        font: chk.font
        color: chk.checked ? chk.tokens.inkPrimary : chk.tokens.inkMuted
        verticalAlignment: Text.AlignVCenter
        leftPadding: chk.indicator.width + chk.spacing
    }
}
