import QtQuick
Rectangle {
    id: pad
    required property real unit
    KeyboardPalette {id: tone}
    radius: 37*unit
    gradient: Gradient {
        GradientStop {position:0; color:tone.surface}
        GradientStop {position:1; color:tone.night?"#1d223b":tone.mix(tone.surface,tone.base,0.24)}
    }
    border.color:tone.night?"#818bb3":tone.mix(tone.surface,tone.text,0.54)
    border.width:Math.max(1,1.5*unit)
    Rectangle {
        anchors.bottom:parent.bottom; anchors.horizontalCenter:parent.horizontalCenter
        width:Math.max(1,pad.unit); height:parent.height*0.09; color:parent.border.color
    }
    property var points: ({})
    property int count:0
    property int maxCount:0
    property double started:0
    property double tapped:0
    property real lastX:0
    property real lastY:0
    property real dx:0
    property real dy:0
    property bool moved:false
    property bool drag:false
    property bool scroll:false
    Timer {id:batch;interval:12;onTriggered:pad.flush()}
    function clear(){
        batch.stop();points={};count=0;maxCount=0;tapped=0
        dx=0;dy=0;moved=false;drag=false;scroll=false
    }
    function flush(){
        batch.stop()
        let x=Math.trunc(dx),y=Math.trunc(dy)
        if(x||y){
            dx-=x;dy-=y
            bridge.send(scroll?"s":"m",Math.max(-2048,Math.min(x,2048)),Math.max(-2048,Math.min(y,2048)))
        }
    }
    function begin(id,x,y){
        if(points[id])return
        if(!count){
            started=Date.now()
            drag=started-tapped<270&&Math.hypot(x-lastX,y-lastY)<43*unit
            if(drag)bridge.send("b",0,1)
            tapped=0
        } else {
            flush();dx=dy=0
            if(drag){drag=false;bridge.send("b",0,0)}
        }
        points[id]={x:x,y:y,ox:x,oy:y}
        count++;maxCount=Math.max(count,maxCount)
    }
    function update(id,x,y){
        let p=points[id]
        if(!p||count!==maxCount||count>2)return
        if(!moved&&Math.hypot(x-p.ox,y-p.oy)<4*unit)return
        moved=true
        scroll=count===2
        let gain=(scroll?-0.38:2.35)/Math.max(unit,0.1)
        dx+=(x-p.x)*gain;dy+=(y-p.y)*gain
        p.x=x;p.y=y
        if(!batch.running)batch.start()
    }
    function end(id){
        let p=points[id]
        if(!p)return
        delete points[id];count--
        if(count)return
        flush()
        let click=!moved&&Date.now()-started<270&&maxCount<=2
        let left=click&&maxCount===1&&!drag
        if(scroll)bridge.send("s",0,0)
        if(drag)bridge.send("b",0,0)
        else if(click){bridge.send("b",maxCount-1,1);bridge.send("b",maxCount-1,0)}
        clear()
        if(left){tapped=Date.now();lastX=p.x;lastY=p.y}
    }
}
