import QtQuick

QtObject {
    id: tokens
    required property bool isSignature
    required property string themeAccent
    required property string themeAccentFg
    required property int themeRadius
    required property bool reducedMotion

    // Color Tokens
    readonly property color bgCanvas: "#070709"
    readonly property color bgRail: "#0D0D11"
    readonly property color bgSurface: "#141419"
    readonly property color bgSurfaceElevated: "#1C1C24"
    readonly property color inkPrimary: "#F7F5F0"
    readonly property color inkMuted: "#9A9AA6"
    readonly property color inkOnAccent: isSignature ? "#FFFFFF" : themeAccentFg

    readonly property color accentPrimary: isSignature ? "#D91424" : themeAccent
    readonly property color accentGlow: isSignature ? "#FF2438" : themeAccent
    readonly property color borderHard: "#F7F5F0"
    readonly property color borderSubtle: "#2D2D38"
    readonly property color shadowHard: "#000000"

    readonly property color statusPositive: "#22C55E"
    readonly property color statusWarning: "#F59E0B"
    readonly property color statusDanger: "#EF4444"
    readonly property color statusInfo: "#38BDF8"

    // Geometry Tokens (structure stays Persona 5; radius follows mode)
    readonly property int radiusCard: isSignature ? 0 : themeRadius
    readonly property int radiusChip: isSignature ? 0 : Math.min(4, themeRadius)
    readonly property int shadowOffset: 6
    readonly property real shearX: -0.07

    // Motion Tokens
    readonly property int durationInstant: reducedMotion ? 0 : 70
    readonly property int durationFast: reducedMotion ? 0 : 140
    readonly property int durationNormal: reducedMotion ? 0 : 240
}
