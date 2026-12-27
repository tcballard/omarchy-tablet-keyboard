import QtQuick
import qs.Ui

BarWidget {
    id: root
    moduleName: "io.github.tcballard.keyboard"
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight
    BarIconButton {
        id: button
        anchors.fill: parent
        bar: root.bar
        text: "\u{F030C}"
        tooltipText: "Omarchy Keyboard"
        onPressed: if (root.bar) root.bar.run("omarchy-shell drawerkeyboard toggle")
    }
}
