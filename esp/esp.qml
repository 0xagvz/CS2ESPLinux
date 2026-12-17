import QtQuick
import QtQuick.Window
import org.kde.layershell 1.0 as LayerShell

Window {
    id: overlay

    visible: false
    color: "transparent"

    // Flags to make that the program works on hyprland using layershell protocol.
    flags: Qt.Window
         | Qt.FramelessWindowHint
         | Qt.WindowStaysOnTopHint
         | Qt.WindowTransparentForInput
         | Qt.WindowDoesNotAcceptFocus
         | Qt.NoDropShadowWindowHint

    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
                             | LayerShell.Window.AnchorBottom
                             | LayerShell.Window.AnchorLeft
                             | LayerShell.Window.AnchorRight
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.activateOnShow: false
    LayerShell.Window.scope: "cheatcs-overlay"
    LayerShell.Window.wantsToBeOnActiveScreen: true

    Component.onCompleted: visible = true

    /* Box example
    Loader {
        source: "./box.qml"
        x: 600
        y: 300
        width: 60
        height: 120
        onLoaded: {
            item.health = 75
        }
    } */ 
}
