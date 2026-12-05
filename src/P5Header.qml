import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: hdr
    required property var tokens
    required property string title
    property string subtitle: ""

    implicitHeight: 54

    RowLayout {
        anchors.fill: parent
        spacing: 12

        // 4-point Phantom Star badge
        Item {
            width: 34
            height: 34
            Canvas {
                anchors.fill: parent
                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    ctx.fillStyle = hdr.tokens.accentPrimary
                    ctx.beginPath()
                    var cx = width / 2, cy = height / 2, r = width * 0.46, ir = width * 0.14
                    ctx.moveTo(cx, cy - r)
                    ctx.lineTo(cx + ir, cy - ir)
                    ctx.lineTo(cx + r, cy)
                    ctx.lineTo(cx + ir, cy + ir)
                    ctx.lineTo(cx, cy + r)
                    ctx.lineTo(cx - ir, cy + ir)
                    ctx.lineTo(cx - r, cy)
                    ctx.lineTo(cx - ir, cy - ir)
                    ctx.closePath()
                    ctx.fill()
                }
            }
        }

        // Angled title plate
        Rectangle {
            Layout.preferredHeight: 40
            Layout.preferredWidth: titleLbl.implicitWidth + 32
            color: hdr.tokens.inkPrimary
            radius: hdr.tokens.radiusChip
            rotation: -0.8

            Label {
                id: titleLbl
                anchors.centerIn: parent
                text: hdr.title
                font.pixelSize: 20
                font.bold: true
                font.letterSpacing: 1.4
                color: hdr.tokens.shadowHard
            }
        }

        Label {
            visible: hdr.subtitle.length > 0
            text: hdr.subtitle
            font.pixelSize: 13
            font.bold: true
            color: hdr.tokens.accentPrimary
            Layout.alignment: Qt.AlignVCenter
        }

        Item { Layout.fillWidth: true }
    }
}
