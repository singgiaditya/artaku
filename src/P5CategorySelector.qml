import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: sel
    required property var tokens
    property var presets: [
        "Emergency Fund",
        "Education",
        "Technology and Devices",
        "Family Responsibilities",
        "Investment",
        "Financial Independence"
    ]
    readonly property string customOption: qsTr("Custom...")
    readonly property bool isCustom: combo.currentIndex === presets.length

    spacing: 8

    function currentCategory() {
        if (isCustom) {
            var trimmed = customField.text.trim()
            return trimmed.length > 0 ? trimmed : "Other"
        }
        return presets[combo.currentIndex] || "Emergency Fund"
    }

    function setCategory(cat) {
        var idx = presets.indexOf(cat)
        if (idx >= 0) {
            combo.currentIndex = idx
            customField.text = ""
        } else {
            combo.currentIndex = presets.length
            customField.text = cat || ""
        }
    }

    P5ComboBox {
        id: combo
        Layout.fillWidth: true
        tokens: sel.tokens
        model: sel.presets.concat([sel.customOption])
        onCurrentIndexChanged: {
            if (sel.isCustom)
                customField.forceActiveFocus()
        }
    }

    P5TextField {
        id: customField
        Layout.fillWidth: true
        visible: sel.isCustom
        tokens: sel.tokens
        hintText: qsTr("Enter custom category...")
    }
}
