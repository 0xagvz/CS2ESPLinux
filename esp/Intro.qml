
import QtQuick

Item {
    id: intro

    signal finished()

    Text {
        id: introText

        anchors.centerIn: parent

        text: "Linux CS2 ESP (by 0xagvz)"
        color: "white"
        font.pixelSize: 32
        font.bold: true

        opacity: 0
        scale: 0.5

        SequentialAnimation {
            running: true
            onFinished: intro.finished()

            ParallelAnimation {
                NumberAnimation {
                    target: introText
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: 500
                    easing.type: Easing.OutCubic
                }

                NumberAnimation {
                    target: introText
                    property: "scale"
                    from: 0.5
                    to: 1.2
                    duration: 1000
                    easing.type: Easing.OutCubic
                }
            }

            NumberAnimation {
                target: introText
                property: "opacity"
                from: 1
                to: 0
                duration: 1000
                easing.type: Easing.InCubic
            }

            PauseAnimation {
                duration: 500
            }
        }
    }
}
