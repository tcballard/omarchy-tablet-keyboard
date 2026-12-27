// Linux evdev physical codes, with a UK 105-key keymap on the receiver.
// Each tuple holds the code, base legend and optional Shift legend.
const rows=[
    [[1,"esc"],[2,"1","!"],[3,"2",'"'],[4,"3","£"],[5,"4","$"],[6,"5","%"],[7,"6","^"],[8,"7","&"],[9,"8","*"],[10,"9","("],[11,"0",")"],[12,"-","_"],[13,"=","+"],[14,"back"],[102,"home"]],
    [[15,"tab"],[16,"q"],[17,"w"],[18,"e"],[19,"r"],[20,"t"],[21,"y"],[22,"u"],[23,"i"],[24,"o"],[25,"p"],[26,"[","{"],[27,"]","}"],[28,"enter"],[107,"end"]],
    [[58,"caps"],[30,"a"],[31,"s"],[32,"d"],[33,"f"],[34,"g"],[35,"h"],[36,"j"],[37,"k"],[38,"l"],[39,";",":"],[40,"'","@"],[86,"\\","|"],[104,"pg up"]],
    [[42,"shift"],[41,"`","¬"],[44,"z"],[45,"x"],[46,"c"],[47,"v"],[48,"b"],[49,"n"],[50,"m"],[51,",","<"],[52,".",">"],[53,"/","?"],[54,"shift"],[103,"↑"],[109,"pg dn"]],
    [[125,"super"],[29,"ctrl"],[56,"alt"],[57,"space"],[100,"alt"],[0,"fn"],[97,"ctrl"],[105,"←"],[108,"↓"],[106,"→"]]
]
const bounds=[
 [10,92,172,252,332,411,491,570,650,730,810,890,970,1050,1180,1276],
 [10,136,216,296,376,456,536,616,696,776,856,936,1001,1075,1180,1276],
 [10,111,191,271,351,431,511,591,671,751,831,911,991,1090,1276],
 [10,130,210,290,370,450,530,610,690,770,850,930,993,1100,1180,1276],
 [10,144,224,304,752,843,934,1024,1108,1192,1276]
]
function layout(){
    let keys=[]
    for (let r=0;r<rows.length;r++) for (let i=0;i<rows[r].length;i++) {
        let k=rows[r][i], left=bounds[r][i], right=bounds[r][i+1]
        if(k[0]===104)left=1180
        keys.push({code:k[0],label:k[1],hi:k[2]||"",row:r,left:left,right:right})
    }
    return keys
}
function fun(c) {
    if (c>=2 && c<=11) return c+57
    if (c===12 || c===13) return c+75
    if (c===14) return 111
    if (c===86) return 43
    return c
}
function legend(key,fn,shift,caps){
    let c=key.code
    if(fn){
        if(c===57)return "switch layout"
        if(c===1)return "exit"
        if(c===14)return "del"
        if(c===86)return shift?"~":"#"
        if(c>=2&&c<=13)return "F"+(c-1)
    }
    if(c===57||c===28||c===125||c===14)return ""
    if(shift && key.hi)return key.hi
    if(key.row===0&&key.hi && c<12) return key.label+" "+key.hi
    if((shift!==caps)&&/^[a-z]$/.test(key.label))return key.label.toUpperCase()
    return key.label
}
