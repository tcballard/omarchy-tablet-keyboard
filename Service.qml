import QtQuick
import Quickshell
import Quickshell.Io

Item {
    id: root
    property var shell: null
    property var manifest: null
    property string omarchyPath: ""
    readonly property bool locked: !!(shell && shell.sessionLocked)
    readonly property string launcher: decodeURIComponent(String(Qt.resolvedUrl("bin/open")).replace(/^file:\/\//, ""))
    onLockedChanged: if (locked) child.running = false
    Component.onDestruction: child.running = false
    Process {
        id: child
        command: [root.launcher]
    }
    IpcHandler {
        target: "drawerkeyboard"
        function status(): string { return child.running ? "open" : "closed" }
        function open(): string {
            if (root.locked) return "locked"
            child.running = true
            return "ok"
        }
        function close(): string { child.running = false; return "ok" }
        function toggle(): string { return child.running ? close() : open() }
        function runtimeVersion(): string { return "0.0.1" }
    }
}
