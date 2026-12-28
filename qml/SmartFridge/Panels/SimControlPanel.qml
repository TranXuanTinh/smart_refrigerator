import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import SmartFridge 1.0
import "../Components"

Rectangle {
    color: Theme.surface
    border.width: 1
    border.color: Theme.surfaceBorder
    radius: Theme.radiusLg

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingMd

        Text {
            text: "ENVIRONMENT & FAULT SIMULATOR"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
            font.letterSpacing: 1.5
        }

        // Ambient Temperature Slider
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingXs

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "Ambient Temperature"
                    color: Theme.textPrimary
                    font.pixelSize: Theme.fontBody
                    Layout.fillWidth: true
                }
                Text {
                    text: simViewModel.ambientTempC.toFixed(1) + " °C"
                    color: Theme.accentCyan
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.Bold
                }
            }

            Slider {
                id: ambientSlider
                Layout.fillWidth: true
                from: 10
                to: 45
                stepSize: 0.5
                value: simViewModel.ambientTempC
                onMoved: simViewModel.ambientTempC = value

                background: Rectangle {
                    x: ambientSlider.leftPadding
                    y: ambientSlider.topPadding + ambientSlider.availableHeight / 2 - height / 2
                    implicitWidth: 200
                    implicitHeight: 6
                    width: ambientSlider.availableWidth
                    height: implicitHeight
                    radius: 3
                    color: Theme.backgroundLight
                    border.width: 1
                    border.color: Theme.surfaceBorder

                    Rectangle {
                        width: ambientSlider.visualPosition * parent.width
                        height: parent.height
                        color: Theme.accentCyan
                        radius: 3
                    }
                }

                handle: Rectangle {
                    x: ambientSlider.leftPadding + ambientSlider.visualPosition * (ambientSlider.availableWidth - width)
                    y: ambientSlider.topPadding + ambientSlider.availableHeight / 2 - height / 2
                    implicitWidth: 18
                    implicitHeight: 18
                    radius: 9
                    color: ambientSlider.pressed ? Theme.backgroundLight : Theme.surface
                    border.width: 2
                    border.color: Theme.accentCyan
                }
            }
        }

        // Time Scale Slider
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingXs

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "Simulation Time Scale"
                    color: Theme.textPrimary
                    font.pixelSize: Theme.fontBody
                    Layout.fillWidth: true
                }
                Text {
                    text: simViewModel.timeScale.toFixed(0) + "x"
                    color: Theme.infoPurple
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.Bold
                }
            }

            Slider {
                id: timeScaleSlider
                Layout.fillWidth: true
                from: 1
                to: 120
                stepSize: 1
                value: simViewModel.timeScale
                onMoved: simViewModel.timeScale = value

                background: Rectangle {
                    x: timeScaleSlider.leftPadding
                    y: timeScaleSlider.topPadding + timeScaleSlider.availableHeight / 2 - height / 2
                    implicitWidth: 200
                    implicitHeight: 6
                    width: timeScaleSlider.availableWidth
                    height: implicitHeight
                    radius: 3
                    color: Theme.backgroundLight
                    border.width: 1
                    border.color: Theme.surfaceBorder

                    Rectangle {
                        width: timeScaleSlider.visualPosition * parent.width
                        height: parent.height
                        color: Theme.infoPurple
                        radius: 3
                    }
                }

                handle: Rectangle {
                    x: timeScaleSlider.leftPadding + timeScaleSlider.visualPosition * (timeScaleSlider.availableWidth - width)
                    y: timeScaleSlider.topPadding + timeScaleSlider.availableHeight / 2 - height / 2
                    implicitWidth: 18
                    implicitHeight: 18
                    radius: 9
                    color: timeScaleSlider.pressed ? Theme.backgroundLight : Theme.surface
                    border.width: 2
                    border.color: Theme.infoPurple
                }
            }
        }

        // Door Toggle
        GlowButton {
            Layout.fillWidth: true
            text: simViewModel.doorOpen ? "DOOR IS OPEN — Click to Close" : "DOOR IS CLOSED — Click to Open"
            isActive: simViewModel.doorOpen
            glowColor: Theme.warningAmber
            onClicked: simViewModel.toggleDoor()
        }

        // Separator
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.surfaceBorder
        }

        Text {
            text: "NTC SENSOR FAULT INJECTION"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
            font.letterSpacing: 1.5
        }

        // Fridge NTC faults
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingXs
            Text { text: "Fridge NTC (PA0)"; color: Theme.textPrimary; font.pixelSize: Theme.fontBody }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingXs
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "OK"; isActive: simViewModel.fridgeFaultMode === 0; glowColor: Theme.accentGreen; onClicked: simViewModel.fridgeFaultMode = 0 }
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "Open"; isActive: simViewModel.fridgeFaultMode === 1; glowColor: Theme.dangerRed; onClicked: simViewModel.fridgeFaultMode = 1 }
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "Short"; isActive: simViewModel.fridgeFaultMode === 2; glowColor: Theme.dangerRed; onClicked: simViewModel.fridgeFaultMode = 2 }
            }
        }

        // Freezer NTC faults
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingXs
            Text { text: "Freezer NTC (PA1)"; color: Theme.textPrimary; font.pixelSize: Theme.fontBody }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingXs
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "OK"; isActive: simViewModel.freezerFaultMode === 0; glowColor: Theme.accentGreen; onClicked: simViewModel.freezerFaultMode = 0 }
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "Open"; isActive: simViewModel.freezerFaultMode === 1; glowColor: Theme.dangerRed; onClicked: simViewModel.freezerFaultMode = 1 }
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "Short"; isActive: simViewModel.freezerFaultMode === 2; glowColor: Theme.dangerRed; onClicked: simViewModel.freezerFaultMode = 2 }
            }
        }

        // Evap NTC faults
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingXs
            Text { text: "Evaporator NTC (PA2)"; color: Theme.textPrimary; font.pixelSize: Theme.fontBody }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingXs
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "OK"; isActive: simViewModel.evapFaultMode === 0; glowColor: Theme.accentGreen; onClicked: simViewModel.evapFaultMode = 0 }
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "Open"; isActive: simViewModel.evapFaultMode === 1; glowColor: Theme.warningAmber; onClicked: simViewModel.evapFaultMode = 1 }
                GlowButton { Layout.fillWidth: true; implicitHeight: 34; text: "Short"; isActive: simViewModel.evapFaultMode === 2; glowColor: Theme.warningAmber; onClicked: simViewModel.evapFaultMode = 2 }
            }
        }

        GlowButton {
            Layout.fillWidth: true
            text: "Clear All Injected Faults"
            glowColor: Theme.accentGreen
            onClicked: simViewModel.resetAllFaults()
        }

        Item { Layout.fillHeight: true }
    }
}
