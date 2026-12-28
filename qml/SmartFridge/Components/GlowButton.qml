import QtQuick 2.15
import QtQuick.Controls 2.15
import SmartFridge 1.0

Button {
    id: root

    property color glowColor: Theme.accentCyan
    property bool isActive: false

    implicitWidth: 120
    implicitHeight: 40

    background: Rectangle {
        radius: Theme.radiusMd
        color: root.isActive ? Qt.rgba(root.glowColor.r, root.glowColor.g, root.glowColor.b, 0.14)
             : root.hovered  ? Theme.surfaceLight
             : Theme.surface
        border.width: root.isActive ? 1.5 : 1
        border.color: root.isActive ? root.glowColor
                    : root.hovered  ? Theme.textDim
                    : Theme.surfaceBorder

        Behavior on color { ColorAnimation { duration: Theme.animFast } }
        Behavior on border.color { ColorAnimation { duration: Theme.animFast } }
    }

    contentItem: Text {
        text: root.text
        color: root.isActive ? root.glowColor : Theme.textPrimary
        font.pixelSize: Theme.fontBody
        font.weight: root.isActive ? Font.DemiBold : Font.Normal
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        Behavior on color { ColorAnimation { duration: Theme.animFast } }
    }
}
