// Omarchy A boot/artwork/omarchy-logo.svg, token-coloured at runtime.
import QtQuick
Canvas {
    id: logo
    property color ink
    onInkChanged: requestPaint()
    onPaint: {
        let c=getContext("2d")
        c.reset()
        c.scale(width/15,height/15)
        c.fillStyle=ink
        // Integer units preserve the breaks in the two interlocking outlines.
        let bars=[[0,0,15,1],[0,0,1,15],[14,0,1,15],[0,14,8,1],[9,14,6,1],
                  [2,2,6,1],[2,2,1,11],[2,12,11,1],[12,2,1,11],[11,2,2,1],
                  [7,0,1,3],[7,12,1,3],[0,7,3,1]]
        for(let b of bars) c.fillRect(b[0],b[1],b[2],b[3])
    }
}
