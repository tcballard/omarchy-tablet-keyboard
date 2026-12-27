import QtQuick
import QtQuick.Window
Window {
    id:win
    visible:true
    width:500;height:480
    minimumWidth:420;minimumHeight:400
    title:"Omarchy Keyboard"
    color:p.paper
    KeyboardPalette {id:p}
    property int idx:0
    readonly property bool idle:bridge.stage==="idle"
    readonly property bool pairing:bridge.stage==="pair"
    readonly property bool waiting:bridge.stage==="waiting"
    readonly property string addr:bridge.addresses[idx]||""
    Item {
        width:420;height:400;anchors.centerIn:parent
        scale:Math.min(win.width/490,win.height/470)
        component Line: Text {
            width:420;color:p.text;font.family:p.family;font.pixelSize:17
            wrapMode:Text.WordWrap;textFormat:Text.PlainText
        }
        Mark {width:36;height:36;ink:p.accent}
        Line {x:54;y:7;text:"OMARCHY KEYBOARD";font.letterSpacing:2.1;color:p.accent;font.pixelSize:15}
        Line {y:69;text:idle?"Share this desktop":pairing?"Pair your keyboard":waiting?"Waiting to reconnect":"Keyboard connected";font.pixelSize:34;font.weight:Font.Medium}
        Line {y:132;color:p.dim;text:idle?(bridge.info||(addr?"Allow one device on your private network to control your keyboard and pointer.":"Join a private network and reopen this window.")):pairing?"Enter "+bridge.ip+" on the tablet. Check the fingerprint before using the code.":waiting?"All keys released. Sharing will stop if the tablet stays offline.":"This device has full keyboard and pointer access."}
        Line {visible:pairing;y:212;font.family:"monospace";font.pixelSize:19;color:p.accent;text:bridge.stamp}
        Line {visible:pairing;y:252;font.pixelSize:42;font.letterSpacing:4;text:bridge.code.slice(0,4)+" "+bridge.code.slice(4)}
        Line {visible:!pairing;y:222;font.pixelSize:26;text:idle?addr:bridge.peer}
        Action {visible:idle&&bridge.addresses.length>1;x:274;y:218;width:146;height:48;size:16;label:"Next address";onClicked:idx=(idx+1)%bridge.addresses.length}
        Line {visible:!idle&&!pairing;y:278;font.pixelSize:16;color:p.dim;text:"Fn + Space switches layout. Fn + Esc disconnects."}
        Action {objectName:"share";y:338;width:420;height:62;primary:true;enabled:!idle||!!addr;label:idle?"Share":"Stop sharing";onClicked:idle?bridge.start(addr):bridge.stop()}
    }
}
