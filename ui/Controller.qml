import QtQuick
import QtQuick.Window
Window {
    id:win
    title:"Omarchy Keyboard"
    visible:true
    visibility:Qt.platform.pluginName==="offscreen"?Window.Windowed:Window.FullScreen
    width:1024;height:768
    color:p.paper
    KeyboardPalette {id:p}
    readonly property string step:bridge.stage
    readonly property bool pairing:step==="code"
    readonly property bool entering:step==="address"||pairing
    property string digits:""
    onStepChanged: digits=step==="address"?bridge.ip:""
    Board {id:board;anchors.fill:parent;visible:win.step==="live"||win.step==="preview"}
    Item {
        id:panel
        visible:!board.visible
        anchors.centerIn:parent
        width:900;height:540
        scale:Math.min(win.width/1000,win.height/680)
        Mark {x:12;y:20;width:48;height:48;ink:p.accent}
        component Line: Text {
            x:12;width:445;color:p.text;font.family:p.family;font.pixelSize:20
            wrapMode:Text.WordWrap;textFormat:Text.PlainText
        }
        Line {y:100;color:p.accent;text:"OMARCHY KEYBOARD";font.letterSpacing:2.4;font.pixelSize:16}
        Line {y:143;text:pairing?"Check the fingerprint":step==="address"?"Connect to your PC":step==="retry"?"Reconnecting…":"Connecting…";font.pixelSize:37;font.weight:Font.Medium}
        Line {
            y:221;color:p.dim;lineHeight:1.24
            text:pairing?"Check that all five groups below match your computer. Only then enter the eight-digit code.":
                bridge.info || (entering?"Open Omarchy Keyboard on your computer. Select Share, then enter the address shown there.":bridge.ip)
        }
        Line {visible:pairing;y:341;font.family:"monospace";color:p.accent;font.pixelSize:22;text:bridge.stamp}
        Line {visible:step==="address";y:365;color:p.dim;font.pixelSize:17;text:"Fn + Space    Switch layout\nFn + Esc         Disconnect";lineHeight:1.4}
        Action {x:12;y:476;width:152;height:60;label:step==="address"?"Quit":"Cancel";onClicked:step==="address"?win.close():bridge.stop()}
        Item {
            x:505;width:395;height:540;visible:entering
            Text {
                width:parent.width;height:88;horizontalAlignment:Text.AlignHCenter;verticalAlignment:Text.AlignVCenter
                font.family:p.family;font.pixelSize:36;color:digits?p.text:p.dim
                text:pairing?("●".repeat(digits.length)+"○".repeat(8-digits.length)):(digits||"IPv4 address")
            }
            Grid {
                y:92;columns:3;spacing:10
                Repeater {
                    model:["1","2","3","4","5","6","7","8","9",".","0","⌫"]
                    Action {
                        required property string modelData
                        objectName:"digit"+modelData
                        label:modelData;width:125;height:80;size:29
                        enabled:!(pairing&&label===".")
                        onClicked:{
                            if(label==="⌫")digits=digits.slice(0,-1)
                            else if(digits.length<(pairing?8:15))digits+=label
                        }
                    }
                }
            }
            Action {
                objectName:"submit";y:456;width:395;height:80;size:22
                primary:true;label:pairing?"Pair keyboard":"Connect"
                enabled:pairing?digits.length===8:digits.length>=7
                onClicked:pairing?bridge.pair(digits):bridge.open(digits)
            }
        }
    }
}
