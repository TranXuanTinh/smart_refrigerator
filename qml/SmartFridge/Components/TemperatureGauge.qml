import QtQuick 2.15
import SmartFridge 1.0

// Pure QtQuick Canvas circular temperature gauge (compatible with Qt6 and Qt5.15).
Item {
    id: root

    property string title: "Zone"
    property real value: 0.0
    property real minValue: -30.0
    property real maxValue: 20.0
    property real setpoint: 4.0
    property color accentColor: Theme.accentCyan
    property string sensorStatus: "OK"
    property int rawAdc: 0

    implicitWidth: 200
    implicitHeight: 220

    readonly property bool sensorFaulted: root.sensorStatus !== "OK"
    readonly property real normalizedValue: {
        var span = Math.max(0.1, root.maxValue - root.minValue)
        return Math.max(0.0, Math.min(1.0, (root.value - root.minValue) / span))
    }

    onNormalizedValueChanged: gaugeCanvas.requestPaint()
    onAccentColorChanged: gaugeCanvas.requestPaint()
    onSensorFaultedChanged: gaugeCanvas.requestPaint()

    Canvas {
        id: gaugeCanvas
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: 176
        height: 176

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var cx = width / 2
            var cy = height / 2
            var r = Math.min(width, height) / 2 - 12
            var startAngle = Math.PI * 0.75
            var totalSweep = Math.PI * 1.5

            // Background track
            ctx.beginPath()
            ctx.arc(cx, cy, r, startAngle, startAngle + totalSweep, false)
            ctx.lineWidth = 10
            ctx.lineCap = "round"
            ctx.strokeStyle = Theme.surfaceBorder
            ctx.stroke()

            // Active value arc
            var activeColor = root.sensorFaulted ? Theme.dangerRed : root.accentColor
            var sweep = totalSweep * (root.sensorFaulted ? 1.0 : root.normalizedValue)
            ctx.beginPath()
            ctx.arc(cx, cy, r, startAngle, startAngle + sweep, false)
            ctx.lineWidth = 10
            ctx.lineCap = "round"
            ctx.strokeStyle = activeColor
            ctx.stroke()
        }

        Column {
            anchors.centerIn: parent
            spacing: 2

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.title.toUpperCase()
                color: Theme.textSecondary
                font.pixelSize: Theme.fontCaption
                font.letterSpacing: 1.5
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.sensorFaulted ? root.sensorStatus : root.value.toFixed(1) + "°C"
                color: root.sensorFaulted ? Theme.dangerRed : Theme.textPrimary
                font.pixelSize: Theme.fontDisplay
                font.weight: Font.Bold
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "SP " + root.setpoint.toFixed(1) + "°C"
                color: root.accentColor
                font.pixelSize: Theme.fontCaption
            }
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: adcLabel.width + Theme.spacingMd
        height: 24
        radius: Theme.radiusFull
        color: Theme.backgroundLight
        border.width: 1
        border.color: root.sensorFaulted ? Theme.dangerRed : Theme.surfaceBorder

        Text {
            id: adcLabel
            anchors.centerIn: parent
            text: "ADC " + root.rawAdc + " (" + root.sensorStatus + ")"
            color: root.sensorFaulted ? Theme.dangerRed : Theme.textSecondary
            font.pixelSize: Theme.fontCaption
        }
    }
}
