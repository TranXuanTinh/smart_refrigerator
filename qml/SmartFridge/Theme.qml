pragma Singleton
import QtQuick 2.15

// Adapted design system from HMI_QT_Embedded/qml/HmiDashboard/Theme.qml
QtObject {
    // ── Colors (Light Theme) ────────────────────────────────────────────
    readonly property color background:      "#F5F7FB"
    readonly property color backgroundLight: "#EEF2F7"
    readonly property color surface:         "#FFFFFF"
    readonly property color surfaceLight:    "#F1F5F9"
    readonly property color surfaceBorder:   "#CBD5E1"

    readonly property color accentCyan:      "#0284C7"
    readonly property color accentGreen:     "#059669"
    readonly property color warningAmber:    "#D97706"
    readonly property color dangerRed:       "#DC2626"
    readonly property color infoPurple:      "#7C3AED"

    readonly property color textPrimary:     "#0F172A"
    readonly property color textSecondary:   "#475569"
    readonly property color textDim:         "#94A3B8"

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
