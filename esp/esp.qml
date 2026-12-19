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

    Item {
        id: overlayRoot
        anchors.fill: parent

        Repeater {
            model: espModel

            delegate: Box {
                required property real sx
                required property real sy
                required property real bw
                required property real bh
                required property real hp
                required property bool draw
                required property string teamColor

                visible: draw
                x: sx
                y: sy
                width: bw
                height: bh
                health: hp
                boxColor: teamColor
            }
        }

        Intro {
            anchors.fill: parent
            onFinished: visible = false
        }
    }
}
