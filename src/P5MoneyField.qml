import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: box
    required property var tokens
    property string hintText: ""
    property int amountValue: 0
    signal amountEdited(int newAmount)

    implicitHeight: 42
    radius: tokens.radiusChip
    color: tokens.bgSurfaceElevated
    border.color: input.activeFocus ? tokens.accentPrimary : tokens.borderSubtle
    border.width: input.activeFocus ? 2 : 1

    function formatDigits(digits) {
        if (!digits || digits.length === 0)
            return ""
        var clean = String(parseInt(digits, 10) || 0)
        if (clean === "0")
            return "0"
        return clean.replace(/\B(?=(\d{3})+(?!\d))/g, ".")
    }

    function setAmount(val) {
        var n = Math.max(0, parseInt(val, 10) || 0)
        amountValue = n
        input.text = n > 0 ? formatDigits(String(n)) : ""
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 8

        Rectangle {
            Layout.preferredWidth: 32
            Layout.preferredHeight: 24
            radius: box.tokens.radiusChip
            color: box.tokens.accentPrimary
            Label {
                anchors.centerIn: parent
                text: "Rp"
                font.pixelSize: 11
                font.bold: true
                color: box.tokens.inkOnAccent
            }
        }

        TextInput {
            id: input
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            color: box.tokens.inkPrimary
            selectionColor: box.tokens.accentPrimary
            selectedTextColor: box.tokens.inkOnAccent
            font.pixelSize: 14
            font.bold: true
            inputMethodHints: Qt.ImhDigitsOnly
            clip: true
            Keys.onEscapePressed: focus = false

            property bool formatting: false

            Label {
                anchors.fill: parent
                verticalAlignment: Text.AlignVCenter
                text: box.hintText
                font.pixelSize: 13
                color: box.tokens.inkMuted
                visible: !input.activeFocus && input.text.length === 0
            }

            onTextEdited: {
                if (formatting) return
                formatting = true
                var digits = text.replace(/\D/g, "")
                var parsed = digits.length > 0 ? (parseInt(digits, 10) || 0) : 0
                box.amountValue = parsed
                var formatted = digits.length > 0 ? box.formatDigits(digits) : ""
                if (text !== formatted) {
                    text = formatted
                    cursorPosition = text.length
                }
                formatting = false
                box.amountEdited(parsed)
            }
        }
    }
}
