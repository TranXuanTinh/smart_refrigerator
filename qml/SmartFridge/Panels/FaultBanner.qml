import QtQuick 2.15
import QtQuick.Layouts 1.15
import SmartFridge 1.0

Rectangle {
    id: root

    visible: diagViewModel.hasAnyFault || fridgeViewModel.buzzerOn
    color: diagViewModel.hasCriticalFault
           ? Qt.rgba(1.0, 0.24, 0.34, 0.22)
           : Qt.rgba(1.0, 0.72, 0.0, 0.18)
    border.width: 1
    border.color: diagViewModel.hasCriticalFault ? Theme.dangerRed : Theme.warningAmber
    radius: Theme.radiusMd
    implicitHeight: Math.max(46, contentCol.implicitHeight + Theme.spacingSm * 2)

    ColumnLayout {
        id: contentCol
        anchors.fill: parent
        anchors.margins: Theme.spacingSm
        spacing: 2

        Text {
            visible: fridgeViewModel.buzzerOn
            text: "ALARM: DOOR OPEN > 60s — BUZZER ACTIVE (" + fridgeViewModel.doorOpenElapsedSec + " s)"
            color: Theme.warningAmber
            font.pixelSize: Theme.fontBody
            font.weight: Font.Bold
        }

        Repeater {
            model: diagViewModel.faultMessages
            delegate: Text {
                text: "FAULT: " + modelData
                color: diagViewModel.hasCriticalFault ? Theme.dangerRed : Theme.warningAmber
                font.pixelSize: Theme.fontBody
                font.weight: Font.DemiBold
            }
        }
    }
}
