import QtQuick
Rectangle {
    id:button
    signal clicked()
    property string label
    property bool primary:false
    property real size:18
    KeyboardPalette {id:p}
    radius:Math.min(height*0.23,16)
    color:touch.pressed?p.glow:primary?p.accent:p.cap
    border.color:primary?p.accent:p.rim
    opacity:enabled?1:0.42
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: clicked()
    Text {
        anchors.centerIn:parent; text:button.label
        color:button.primary||touch.pressed?p.accentInk:p.text
        font.family:p.family; font.pixelSize:button.size
    }
    MouseArea {id:touch;anchors.fill:parent;onClicked:button.clicked()}
}
