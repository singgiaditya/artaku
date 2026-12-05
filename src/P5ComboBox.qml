import QtQuick
import QtQuick.Controls

ComboBox {
    id: cb
    required property var tokens

    implicitHeight: 42
    font.pixelSize: 13
    font.bold: true

    contentItem: Text {
        leftPadding: 12
        rightPadding: 28
        text: cb.displayText.length > 0 ? cb.displayText : qsTr("All")
        font: cb.font
        color: cb.tokens.inkPrimary
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Text {
        x: cb.width - width - 12
        y: (cb.height - height) / 2
        text: "v"
        font.pixelSize: 12
        font.bold: true
        color: cb.tokens.accentPrimary
    }

    background: Rectangle {
        radius: cb.tokens.radiusChip
        color: cb.tokens.bgSurfaceElevated
        border.color: cb.activeFocus || cb.popup.visible ? cb.tokens.accentPrimary : cb.tokens.borderSubtle
        border.width: cb.activeFocus || cb.popup.visible ? 2 : 1
    }

    delegate: ItemDelegate {
        required property var modelData
        required property int index
        width: cb.width
        height: 36
        highlighted: cb.highlightedIndex === index

        contentItem: Text {
            text: String(modelData).length > 0 ? String(modelData) : qsTr("All")
            color: highlighted ? cb.tokens.inkOnAccent : cb.tokens.inkPrimary
            font.pixelSize: 13
            font.bold: highlighted
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            color: highlighted ? cb.tokens.accentPrimary : cb.tokens.bgRail
        }
    }

    popup: Popup {
        y: cb.height + 4
        width: cb.width
        implicitHeight: Math.min(240, contentItem.implicitHeight + 4)
        padding: 2

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: cb.popup.visible ? cb.delegateModel : null
            currentIndex: cb.highlightedIndex
        }

        background: Rectangle {
            radius: cb.tokens.radiusChip
            color: cb.tokens.bgRail
            border.color: cb.tokens.accentPrimary
            border.width: 2
        }
    }
}
