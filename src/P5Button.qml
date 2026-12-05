import QtQuick
import QtQuick.Controls

Item {
    id: btn
    required property var tokens
    required property string text
    property bool primary: true
    signal clicked()

    implicitWidth: Math.max(96, lbl.implicitWidth + 28)
    implicitHeight: 36
    opacity: btn.enabled ? 1.0 : 0.45

    Rectangle {
        anchors.fill: face
        anchors.leftMargin: ma.pressed ? 1 : 4
        anchors.topMargin: ma.pressed ? 1 : 4
        anchors.rightMargin: ma.pressed ? -1 : -4
        anchors.bottomMargin: ma.pressed ? -1 : -4
        color: btn.tokens.shadowHard
        radius: btn.tokens.radiusChip
        rotation: -0.8
    }

    Rectangle {
        id: face
        anchors.fill: parent
        anchors.leftMargin: ma.pressed ? 2 : 0
        anchors.topMargin: ma.pressed ? 2 : 0
        radius: btn.tokens.radiusChip
        color: btn.primary ? btn.tokens.accentPrimary : btn.tokens.bgSurfaceElevated
        border.color: btn.primary ? btn.tokens.borderHard : btn.tokens.borderSubtle
        border.width: 2
        rotation: -0.8

        Label {
            id: lbl
            anchors.centerIn: parent
            text: btn.text.toUpperCase()
            font.pixelSize: 12
            font.bold: true
            font.letterSpacing: 0.8
            color: btn.primary ? btn.tokens.inkOnAccent : btn.tokens.inkPrimary
        }
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        enabled: btn.enabled
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: btn.clicked()
    }
}
