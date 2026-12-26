import QtQuick 2.15
import QtQuick.Layouts 1.15
import SmartFridge 1.0
import "../Components"

Rectangle {
    color: Theme.surface
    border.width: 1
    border.color: Theme.surfaceBorder
    radius: Theme.radiusLg
    implicitHeight: 190

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingMd

        Text {
            text: "ACTUATORS & PROTECTION TIMERS"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
            font.letterSpacing: 1.5
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 4
            rowSpacing: Theme.spacingSm
            columnSpacing: Theme.spacingSm

            StatusPill {
                Layout.fillWidth: true
                label: "Compressor"
                active: fridgeViewModel.compressorOn
                activeColor: Theme.accentCyan
            }
            StatusPill {
                Layout.fillWidth: true
                label: "Evap Fan"
                active: fridgeViewModel.evaporatorFanOn
                activeColor: Theme.accentGreen
            }
            StatusPill {
                Layout.fillWidth: true
                label: "Defrost Heater"
                active: fridgeViewModel.defrostHeaterOn
                activeColor: Theme.warningAmber
            }
            StatusPill {
                Layout.fillWidth: true
                label: "Alarm Buzzer"
                active: fridgeViewModel.buzzerOn
                activeColor: Theme.dangerRed
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            rowSpacing: Theme.spacingXs
            columnSpacing: Theme.spacingLg

            Text {
                text: "Anti-Short-Cycle: " + (fridgeViewModel.antiShortCycleRemainingSec > 0
                      ? fridgeViewModel.antiShortCycleRemainingSec + " s"
                        + (fridgeViewModel.antiShortCycleBlocked ? " (BLOCKED)" : " (cooldown)")
                      : "READY")
                color: fridgeViewModel.antiShortCycleBlocked ? Theme.warningAmber : Theme.textSecondary
                font.pixelSize: Theme.fontBody
            }

            Text {
                text: "Door Monitor: " + fridgeViewModel.doorState
                      + (fridgeViewModel.doorOpenElapsedSec > 0
                         ? " (" + fridgeViewModel.doorOpenElapsedSec + " s)"
                         : "")
                color: fridgeViewModel.buzzerOn ? Theme.dangerRed : Theme.textSecondary
                font.pixelSize: Theme.fontBody
            }

            Text {
                text: "Comp Runtime: " + fridgeViewModel.accumulatedCompressorSec
                      + " / " + fridgeViewModel.defrostIntervalSec + " s"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontBody
            }

            Text {
                text: fridgeViewModel.activeModeKey === "super"
                      ? "SuperFreeze Left: " + fridgeViewModel.superFreezeRemainingSec + " s"
                      : fridgeViewModel.activeModeKey === "defrost"
                      ? "Defrost Timer Left: " + fridgeViewModel.defrostRemainingSec + " s"
                      : fridgeViewModel.activeModeKey === "fault"
                      ? "Safe Duty Timer: " + fridgeViewModel.safeModeRemainingSec + " s"
                      : "HSM Status: Nominal"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontBody
            }
        }
    }
}
