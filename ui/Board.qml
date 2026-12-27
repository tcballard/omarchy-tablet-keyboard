import QtQuick
import Keyboard 1.0
import "Keys.js" as Keys

Item {
    id: board
    objectName: "keyboard"
    property bool expanded: false
    property bool fn: false
    property bool fnHeld: false
    property bool fnUsed: false
    property bool caps: false
    property bool shiftNext: false
    property bool softShift: false
    property var held: ({})
    property var contacts: ({})
    property int revision: 0
    readonly property bool shifted: {let r=revision;return !!(held[42]||held[54]||shiftNext)}
    readonly property real sx: width/1276
    readonly property real sy: height/865
    readonly property real u: Math.min(sx,sy)
    property var keys: Keys.layout()
    readonly property var y0: expanded?[40,197,354,511,668]:[40,126,215,305,396]
    readonly property var y1: expanded?[181,338,495,652,818]:[113,202,293,383,481]
    KeyboardPalette { id: pal }
    function clear(){
        held={};contacts={};fn=false;fnHeld=false;fnUsed=false;caps=false
        shiftNext=false;softShift=false;pad.clear(); revision++
    }
    function cancel(){
        bridge.send("r",0,0)
        clear()
    }
    Connections {
        target: bridge
        function onReset(){board.clear()}
    }
    onWidthChanged: if (visible && width>1 && pad) cancel()
    onHeightChanged: if (visible && height>1 && pad) cancel()
    function hit(x,y){
        for(let i=0;i<list.count;i++){
            let k=list.itemAt(i)
            if(x>=k.x-4*sx && x<k.x+k.width+4*sx && y>=k.y-5*sy && y<k.y+k.height+5*sy){
                if(k.key.code===28 && y>y1[1]*sy && x<k.x+12*sx) continue
                return k.key.code
            }
        }
        return -1
    }
    function keyEdge(c,down) {
        let n=held[c]||0
        if(down){
            held[c]=n+1
            if(!n)bridge.send("k",c,1)
        }else if(n){
            if(n===1){delete held[c];bridge.send("k",c,0)}
            else held[c]=n-1
        }
        revision++
    }
    function press(id,x,y){
        if(contacts[id]!==undefined)return
        const code=hit(x,y)
        if(code<0){
            if(pad.visible&&x>=pad.x&&x<pad.x+pad.width&&y>=pad.y&&y<pad.y+pad.height){
                markChord()
                pad.begin(id,x,y)
            }
            return
        }
        if(code===0) {
            if(fnHeld)return
            contacts[id]={code:0,was:fn}
            fnHeld=true;fn=true;fnUsed=false;return
        }
        if(fn){
            fnUsed=true
            if(code===1){cancel();bridge.stop();return}
            if(code===57){
                cancel(); expanded=!expanded;return
            }
        }
        markChord()
        let c=fn?Keys.fun(code):code
        contacts[id]={code:c,original:code,used:false}
        if(fn&&!fnHeld)fn=false
        if(c===58)caps=!caps
        if(c===42||c===54) {
            if(shiftNext){shiftNext=false;contacts[id].used=true}
        }else if(shiftNext){
            shiftNext=false;softShift=true;keyEdge(42,true)
        }
        keyEdge(c,true)
    }
    function markChord(){
        for(let i in contacts)contacts[i].used=true
    }
    function release(id){
        let t=contacts[id]
        if(t===undefined){pad.end(id);return}
        delete contacts[id]
        if(t.code===0){fnHeld=false;fn=!t.was&&!fnUsed;return}
        keyEdge(t.code,false)
        if((t.code===42||t.code===54)&&!t.used)shiftNext=true
        if(softShift&&t.code!==42&&t.code!==54) {
            softShift=false;keyEdge(42,false)
        }
    }
    Rectangle {
        anchors.fill:parent
        gradient: Gradient {
            GradientStop { position:0;color:pal.paper }
            GradientStop { position:1;color:pal.night?"#060816":pal.paper }
        }
    }
    Repeater {
        id:list
        model:board.keys
        delegate: Item {
            required property var modelData
            readonly property var key:modelData
            readonly property int c:key.code
            readonly property bool big:c===28
            readonly property bool pressed:{
                let r=board.revision
                if(c===0)return board.fn
                if(c===58)return board.caps
                if(c===42||c===54)return !!board.held[c]||board.shiftNext
                return !!board.held[board.fn?Keys.fun(c):c]
            }
            readonly property color face: pressed ? (big?pal.text:pal.accent) : big?pal.accent:pal.cap
            readonly property color ink: pressed&&big?pal.base : pressed||big?pal.accentInk:pal.text
            objectName:"key"+c
            x:Math.round(key.left*board.sx)
            y:Math.round(board.y0[key.row]*board.sy)
            width:Math.round((key.right-10)*board.sx)-x
            height:Math.round(board.y1[big?2:key.row]*board.sy)-y
            Rectangle {
                visible:!parent.big
                anchors.fill:parent
                radius:Math.round(14*board.u)
                gradient:Gradient {
                    GradientStop { position:0; color:pressed?face:pal.mix(pal.cap,pal.text,0.015) }
                    GradientStop { position:1; color:pressed?pal.glow:pal.lower }
                }
                border.color:pressed?pal.accent:pal.mix(pal.lower,pal.rim,0.52)
                border.width:Math.max(1,board.u*0.85)
            }
            Loader {
                anchors.fill:parent
                active:big||c===14||c===125||[103,105,106,108].includes(c)
                visible:!(c===14&&board.fn)
                sourceComponent:c===125?brand:glyph
            }
            Component {
                id:brand
                Item {
                    Mark {
                        anchors.centerIn:parent
                        width:Math.round(62*board.u);height:width
                        ink:pressed?pal.accentInk:pal.accent
                    }
                }
            }
            Component {
                id:glyph
                Canvas {
                    property color paintInk:big?(pressed?pal.base:pal.accentInk):ink
                    property color paintFace:face
                    onPaintInkChanged:requestPaint()
                    onPaintFaceChanged:requestPaint()
                    onPaint:{
                        let p=getContext("2d")
                        p.reset()
                        p.strokeStyle=paintInk;p.lineJoin="round";p.lineCap="round"
                        if(big){
                            let w=width,h=height,r=14*board.u,l=15*board.sx,j=h*0.49
                            let fill=p.createLinearGradient(0,0,0,h)
                            fill.addColorStop(0,pressed?paintFace:pal.mix(pal.accent,pal.glow,0.45))
                            fill.addColorStop(1,pressed?paintFace:pal.glow)
                            p.fillStyle=fill;p.beginPath()
                            p.moveTo(r,0);p.lineTo(w-r,0);p.quadraticCurveTo(w,0,w,r)
                            p.lineTo(w,h-r);p.quadraticCurveTo(w,h,w-r,h)
                            p.lineTo(l+r,h);p.quadraticCurveTo(l,h,l,h-r)
                            p.lineTo(l,j+r);p.quadraticCurveTo(l,j,l*0.5,j)
                            p.quadraticCurveTo(0,j,0,j-r);p.lineTo(0,r);p.quadraticCurveTo(0,0,r,0)
                            p.closePath();p.fill()
                        }
                        p.translate(width/2+(big?4*board.u:0),height/2)
                        p.scale(board.u,board.u)
                        p.strokeStyle=paintInk.toString()
                        p.lineWidth=big?5:3.4
                        p.beginPath()
                        if(big){
                            p.moveTo(21,-15);p.lineTo(21,6);p.quadraticCurveTo(21,11,16,11)
                            p.lineTo(-24,11);p.lineTo(-12,-1);p.moveTo(-24,11);p.lineTo(-12,23)
                        }else if(c===14){
                            p.moveTo(-22,0);p.lineTo(-10,-14);p.lineTo(20,-14);p.lineTo(20,14)
                            p.lineTo(-10,14);p.closePath()
                            p.moveTo(-3,-6);p.lineTo(9,6);p.moveTo(-3,6);p.lineTo(9,-6)
                        }else{
                            p.rotate((c===103?-0.5:c===108?0.5:c===105?1:0)*Math.PI)
                            p.moveTo(-12,0);p.lineTo(12,0);p.lineTo(2,-10);p.moveTo(12,0);p.lineTo(2,10)
                        }
                        p.stroke()
                    }
                }
            }
            Text {
                visible:!big && c!==125 && ![103,105,106,108].includes(c)
                anchors.centerIn:parent
                anchors.verticalCenterOffset:key.row===0&&c>=2&&c<=11?-5*board.u:key.row===0?0:key.label.length===1?-3*board.u:0
                color:ink
                text:Keys.legend(key,board.fn,board.shifted,board.caps)
                font.family:pal.family
                font.pixelSize: Math.round(board.u*(key.row===0?(c===102||c===1?24:27):c===57?24:key.label.length>1?24:37))
                textFormat:Text.PlainText
            }
            Rectangle {
                visible:c===57&&!board.fn
                width:34*board.u; height:4*board.u;radius:height/2
                x:(parent.width-width)/2;y:parent.height*0.28
                color:ink
            }
        }
    }
    Pad {
        id:pad
        objectName:"pad"
        visible:!expanded
        x:210*board.sx; y:507*board.sy
        width:856*board.sx; height:324*board.sy
        unit:board.u
    }
    TouchSurface {
        objectName:"touch"
        anchors.fill:parent
        onDown:(id,x,y)=>board.press(id,x,y)
        onMove:(id,x,y)=>pad.update(id,x,y)
        onUp:(id,x,y)=>{ pad.update(id,x,y);board.release(id) }
        onCancelled:if(Object.keys(board.contacts).length||pad.count)board.cancel()
    }
}
