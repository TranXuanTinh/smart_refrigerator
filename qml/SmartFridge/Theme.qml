pragma Singleton
import QtQuick 2.15

// Adapted design system from HMI_QT_Embedded/qml/HmiDashboard/Theme.qml
QtObject {
    // ── Colors ──────────────────────────────────────────────────────────
    readonly property color background:      "#0A0E17"
    readonly property color backgroundLight: "#131A2B"
    readonly property color surface:         "#1A2236"
    readonly property color surfaceLight:    "#243048"
    readonly property color surfaceBorder:   "#2A3654"

    readonly property color accentCyan:      "#00D4FF"
    readonly property color accentGreen:     "#00E676"
    readonly property color warningAmber:    "#FFB800"
    readonly property color dangerRed:       "#FF3D57"
    readonly property color infoPurple:      "#B388FF"

    readonly property color textPrimary:     "#FFFFFF"
    readonly property color textSecondary:   "#8899B4"
    readonly property color textDim:         "#4A5568"

    // ── Spacing ─────────────────────────────────────────────────────────
    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 16
    readonly property int spacingLg: 24
    readonly property int spacingXl: 32

    // ── Border radius ───────────────────────────────────────────────────
    readonly property int radiusSm:   8
    readonly property int radiusMd:   12
    readonly property int radiusLg:   16
    readonly property int radiusFull: 999

    // ── Typography ──────────────────────────────────────────────────────
    readonly property int fontCaption: 11
    readonly property int fontBody:    13
    readonly property int fontTitle:   16
    readonly property int fontHeading: 22
    readonly property int fontDisplay: 30

    // ── Animation durations ─────────────────────────────────────────────
    readonly property int animFast:   150
    readonly property int animNormal: 280
}
