import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Layouts 1.15
import SmartFridge 1.0
import "Components"
import "Panels"

Window {
    id: root

    width: 1280
    height: 780
    minimumWidth: 1024
    minimumHeight: 680
    visible: true
    color: Theme.background
    title: qsTr("Smart Refrigerator Controller & HMI Simulator")

    // Top accent bar reflecting active HSM state
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 3
        color: fridgeViewModel.hsmStateColor
        Behavior on color { ColorAnimation { duration: Theme.animNormal } }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingLg
        spacing: Theme.spacingMd

        // ── Header Bar ──────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingMd

            ColumnLayout {
                spacing: 2
                Text {
                    text: "SMART REFRIGERATOR CONTROLLER"
                    color: Theme.textPrimary
                    font.pixelSize: Theme.fontHeading
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
                Text {
                    text: "Active Object HSM • Pure C++17 Core • MVVM Simulator"
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontCaption
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                height: 36
                width: stateText.width + Theme.spacingLg * 2
                radius: Theme.radiusFull
                color: Qt.rgba(0, 0, 0, 0.35)
                border.width: 1
                border.color: fridgeViewModel.hsmStateColor

                Text {
                    id: stateText
                    anchors.centerIn: parent
                    text: fridgeViewModel.hsmState.toUpperCase()
                    color: fridgeViewModel.hsmStateColor
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.Bold
                    font.letterSpacing: 1.2
                }
            }
        }

        // ── Active Faults / Door Alarm Banner ───────────────────────────
        FaultBanner {
            Layout.fillWidth: true
        }

        // ── Main Dual-Pane Dashboard ────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spacingMd

            // Left: Telemetry & Actuators
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 740
                spacing: Theme.spacingMd

                CompartmentPanel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                ActuatorPanel {
                    Layout.fillWidth: true
                }
            }

            // Right: Simulation Controls
            SimControlPanel {
                Layout.fillHeight: true
                Layout.preferredWidth: 380
            }
        }

        // ── Bottom Mode Selector Bar ────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            height: 60
            radius: Theme.radiusLg
            color: Theme.surface
            border.width: 1
            border.color: Theme.surfaceBorder

            RowLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingSm
                spacing: Theme.spacingMd

                GlowButton {
                    Layout.fillWidth: true
                    text: "NORMAL COOLING"
                    glowColor: Theme.accentCyan
                    isActive: fridgeViewModel.activeModeKey === "normal"
                    onClicked: fridgeViewModel.setNormalMode()
                }

                GlowButton {
                    Layout.fillWidth: true
                    text: "ECO MODE"
                    glowColor: Theme.accentGreen
                    isActive: fridgeViewModel.activeModeKey === "eco"
                    onClicked: fridgeViewModel.setEcoMode()
                }

                GlowButton {
                    Layout.fillWidth: true
                    text: "SUPER FREEZE"
                    glowColor: Theme.infoPurple
                    isActive: fridgeViewModel.activeModeKey === "super"
                    onClicked: fridgeViewModel.setSuperFreezeMode()
                }

                GlowButton {
                    Layout.fillWidth: true
                    text: "FORCE DEFROST"
                    glowColor: Theme.warningAmber
                    isActive: fridgeViewModel.activeModeKey === "defrost"
                    onClicked: fridgeViewModel.forceDefrost()
                }
            }
        }
    }

    Shortcut {
        sequence: "Escape"
        onActivated: Qt.quit()
    }
}
