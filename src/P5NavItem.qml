import QtQuick
import QtQuick.Controls

Item {
    id: nav
    required property var tokens
    required property string label
    required property int indexNumber
    property bool active: false
    signal clicked()

    implicitHeight: 44

    Rectangle {
        id: shadowPlate
        anchors.fill: plate
        anchors.leftMargin: 4
        anchors.topMargin: 4
        anchors.rightMargin: -4
        anchors.bottomMargin: -4
        visible: nav.active
        color: nav.tokens.shadowHard
        radius: nav.tokens.radiusChip
        rotation: nav.active ? -1.2 : 0
    }

    Rectangle {
        id: plate
        anchors.fill: parent
        anchors.leftMargin: nav.active ? 8 : (ma.containsMouse ? 4 : 0)
        anchors.rightMargin: nav.active ? 0 : 8
        radius: nav.tokens.radiusChip
        color: nav.active ? nav.tokens.accentPrimary : (ma.containsMouse ? nav.tokens.bgSurfaceElevated : "transparent")
        border.color: nav.active ? nav.tokens.borderHard : "transparent"
        border.width: nav.active ? 2 : 0
        rotation: nav.active ? -1.2 : 0

        Behavior on anchors.leftMargin {
            NumberAnimation { duration: nav.tokens.durationFast; easing.type: Easing.OutCubic }
        }

        Row {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 10
            spacing: 10

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: String(nav.indexNumber)
                font.pixelSize: 13
                font.bold: true
                color: nav.active ? nav.tokens.inkOnAccent : nav.tokens.accentPrimary
            }

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: nav.label.toUpperCase()
                font.pixelSize: 13
                font.bold: true
                font.letterSpacing: 1.0
                color: nav.active ? nav.tokens.inkOnAccent : nav.tokens.inkPrimary
            }
        }
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: nav.clicked()
    }
}
