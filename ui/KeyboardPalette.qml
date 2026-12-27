import QtQuick
QtObject {
    readonly property string hex: bridge.colours
    readonly property bool themed: /^[0-9a-fA-F]{18}$/.test(hex)
    readonly property color base: themed ? "#" + hex.slice(0,6) : "#131524"
    readonly property color text: themed ? "#" + hex.slice(6,12) : "#c2cdf5"
    readonly property color accent: themed ? "#" + hex.slice(12) : "#7aa2f7"
    readonly property bool night: !themed || (text.toString()==="#c0caf5" && accent.toString()==="#7aa2f7")
    function mix(a,b,f) {return Qt.rgba(a.r+(b.r-a.r)*f,a.g+(b.g-a.g)*f,a.b+(b.b-a.b)*f,1)}
    readonly property color paper: night ? "#090b18" : mix(base,text,0.012)
    readonly property color cap: night ? "#252b41" : mix(base,text,0.115)
    readonly property color lower: night ? "#1d2235" : mix(base,text,0.074)
    readonly property color rim: night ? "#363e58" : mix(base,text,0.21)
    readonly property color surface: night ? "#242a48" : mix(mix(base,text,0.105),accent,0.06)
    readonly property color glow: night ? "#6a90f8" : mix(accent,base,0.09)
    readonly property color dim: mix(base,text,0.72)
    readonly property color accentInk: (accent.r*0.2126+accent.g*0.7152+accent.b*0.0722)>0.52 ? "#101429" : "#ffffff"
    readonly property string family: "Noto Sans"
}
