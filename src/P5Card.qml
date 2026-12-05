import QtQuick

Item {
    id: card
    required property var tokens
    property color fillColor: tokens.bgSurface
    property color borderColor: tokens.borderSubtle
    property color accentStripeColor: tokens.accentPrimary
    property bool showStripe: true
    property bool tilted: false
    property real tiltAngle: -0.7
    property int borderWidth: 2
    property int shadowOffset: tokens.shadowOffset
    default property alias content: innerContainer.data

    implicitHeight: 100
    rotation: tilted ? tiltAngle : 0

    // Hard comic offset shadow
    Rectangle {
        anchors.fill: bodyRect
        anchors.leftMargin: card.shadowOffset
        anchors.topMargin: card.shadowOffset
        anchors.rightMargin: -card.shadowOffset
        anchors.bottomMargin: -card.shadowOffset
        radius: card.tokens.radiusCard
        color: card.tokens.shadowHard
        border.color: card.tokens.accentPrimary
        border.width: 1
    }

    Rectangle {
        id: bodyRect
        anchors.fill: parent
        radius: card.tokens.radiusCard
        color: card.fillColor
        border.color: card.borderColor
        border.width: card.borderWidth

        // Dynamic angled accent stripe on left edge
        Rectangle {
            visible: card.showStripe
            width: 8
            height: parent.height
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            color: card.accentStripeColor
        }

        Item {
            id: innerContainer
            anchors.fill: parent
            anchors.leftMargin: card.showStripe ? 12 : 0
        }
    }
}
