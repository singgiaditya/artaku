import QtQuick
import QtQuick.Controls

TextField {
    id: tf
    required property var tokens
    property string hintText: ""

    implicitHeight: 42
    color: tokens.inkPrimary
    placeholderText: (activeFocus || text.length > 0) ? "" : hintText
    placeholderTextColor: tokens.inkMuted
    selectionColor: tokens.accentPrimary
    selectedTextColor: tokens.inkOnAccent
    font.pixelSize: 13
    leftPadding: 12
    rightPadding: 12
    topPadding: 10
    bottomPadding: 10
    Keys.onEscapePressed: focus = false

    background: Rectangle {
        radius: tf.tokens.radiusChip
        color: tf.tokens.bgSurfaceElevated
        border.color: tf.activeFocus ? tf.tokens.accentPrimary : tf.tokens.borderSubtle
        border.width: tf.activeFocus ? 2 : 1
    }
}
