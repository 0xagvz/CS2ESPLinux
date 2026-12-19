import QtQuick

Item {
    id: root

    // Health properties
    property real health: 100
    property real maxHealth: 100

    // Colors
    property color boxColor: "#00e676"
    property color healthColor: "#ff5252"
    property color barBackgroundColor: "#66000000"
    property int borderWidth: 1
    property real barWidth: 4
    property real barGap: 4
    property bool showHealthBar: true

    readonly property real healthRatio:
        maxHealth > 0 ? Math.max(0, Math.min(1, health / maxHealth)) : 0

    // Box
    Rectangle {
        id: rect
        anchors.fill: parent
        color: "transparent"
        border.color: root.boxColor
        border.width: root.borderWidth
    }

    // Health bar
    Rectangle {
        id: lifeRect
        visible: root.showHealthBar
        width: root.barWidth
        height: root.height

        anchors.right: rect.left
        anchors.rightMargin: root.barGap

        color: root.barBackgroundColor

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            height: parent.height * root.healthRatio
            color: root.healthColor
        }
    }
}
