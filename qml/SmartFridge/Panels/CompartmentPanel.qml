import QtQuick 2.15
import QtQuick.Layouts 1.15
import SmartFridge 1.0
import "../Components"

Rectangle {
    color: Theme.surface
    border.width: 1
    border.color: Theme.surfaceBorder
    radius: Theme.radiusLg
    implicitHeight: 330

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingMd

        Text {
            text: "COMPARTMENT TELEMETRY"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
            font.letterSpacing: 1.5
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spacingMd

            // Fridge Gauge + Setpoint Buttons
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignHCenter
                spacing: Theme.spacingSm

                TemperatureGauge {
                    Layout.alignment: Qt.AlignHCenter
                    title: "Fridge"
                    value: fridgeViewModel.fridgeTempC
                    minValue: -2
                    maxValue: 20
                    setpoint: fridgeViewModel.fridgeSetpointC
                    accentColor: Theme.accentCyan
                    sensorStatus: diagViewModel.fridgeSensorStatus
                    rawAdc: diagViewModel.fridgeRawAdc
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: Theme.spacingSm
                    GlowButton {
                        text: "-"
                        implicitWidth: 42
                        implicitHeight: 32
                        onClicked: fridgeViewModel.adjustFridgeSetpoint(-0.5)
                    }
                    Text {
                        text: "Set"
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontCaption
                    }
                    GlowButton {
                        text: "+"
                        implicitWidth: 42
                        implicitHeight: 32
                        onClicked: fridgeViewModel.adjustFridgeSetpoint(0.5)
                    }
                }
            }

            // Freezer Gauge + Setpoint Buttons
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignHCenter
                spacing: Theme.spacingSm

                TemperatureGauge {
                    Layout.alignment: Qt.AlignHCenter
                    title: "Freezer"
                    value: fridgeViewModel.freezerTempC
                    minValue: -30
                    maxValue: 5
                    setpoint: fridgeViewModel.freezerSetpointC
                    accentColor: Theme.infoPurple
                    sensorStatus: diagViewModel.freezerSensorStatus
                    rawAdc: diagViewModel.freezerRawAdc
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: Theme.spacingSm
                    GlowButton {
                        text: "-"
                        implicitWidth: 42
                        implicitHeight: 32
                        onClicked: fridgeViewModel.adjustFreezerSetpoint(-1.0)
                    }
                    Text {
                        text: "Set"
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontCaption
                    }
                    GlowButton {
                        text: "+"
                        implicitWidth: 42
                        implicitHeight: 32
                        onClicked: fridgeViewModel.adjustFreezerSetpoint(1.0)
                    }
                }
            }

            // Evaporator Coil Gauge
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignHCenter
                spacing: Theme.spacingSm

                TemperatureGauge {
                    Layout.alignment: Qt.AlignHCenter
                    title: "Evaporator"
                    value: fridgeViewModel.evapTempC
                    minValue: -32
                    maxValue: 20
                    setpoint: 8.0
                    accentColor: Theme.warningAmber
                    sensorStatus: diagViewModel.evapSensorStatus
                    rawAdc: diagViewModel.evapRawAdc
                }

                Item {
                    implicitHeight: 32
                    Layout.alignment: Qt.AlignHCenter
                    Text {
                        anchors.centerIn: parent
                        text: "Defrost >= 8°C"
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontCaption
                    }
                }
            }
        }
    }
}
