import QtQuick 2.15
import SmartFridge 1.0

Rectangle {
    id: root

    property string label: ""
    property bool active: false
    property color activeColor: Theme.accentGreen

    implicitHeight: 32
    implicitWidth: Math.max(110, row.implicitWidth + Theme.spacingMd * 2)
    radius: Theme.radiusFull
    color: root.active ? Qt.rgba(root.activeColor.r, root.activeColor.g, root.activeColor.b, 0.16)
                       : Theme.backgroundLight
    border.width: 1
    border.color: root.active ? root.activeColor : Theme.surfaceBorder

    Row {
        id: row
        anchors.centerIn: parent
        spacing: Theme.spacingSm

        Rectangle {
            width: 8
            height: 8
            radius: 4
            anchors.verticalCenter: parent.verticalCenter
            color: root.active ? root.activeColor : Theme.textDim
        }

        Text {
            text: root.label
            color: root.active ? Theme.textPrimary : Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.weight: root.active ? Font.DemiBold : Font.Normal
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    Behavior on border.color { ColorAnimation { duration: Theme.animFast } }
}
