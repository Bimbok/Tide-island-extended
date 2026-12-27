import QtQuick

Item {
    id: root

    property bool active: false
    property real contentOpacity: 1
    property int dotSize: 4
    property color dotColor: "#ff453a"
    property string durationText: ""
    property string textFontFamily: ""

    readonly property bool showsDuration: durationText !== ""

    implicitWidth: showsDuration ? (dotSize + 4 + durationLabel.implicitWidth) : dotSize
    implicitHeight: showsDuration ? Math.max(dotSize, durationLabel.implicitHeight) : dotSize
    width: implicitWidth
    height: implicitHeight
    opacity: active ? contentOpacity : 0
    visible: active || opacity > 0.01

    onActiveChanged: {
        if (!active)
            core.opacity = 1.0;
    }

    Behavior on opacity {
        NumberAnimation {
            duration: root.active ? 180 : 220
            easing.type: Easing.InOutQuad
        }
    }

    Rectangle {
        id: core
        width: root.dotSize
        height: root.dotSize
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        radius: width / 2
        color: root.dotColor
        opacity: 1.0
    }

    Text {
        id: durationLabel
        visible: root.showsDuration
        anchors.left: core.right
        anchors.leftMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        text: root.durationText
        color: root.dotColor
        font.family: root.textFontFamily
        font.pixelSize: 10
        font.weight: Font.DemiBold
    }

    SequentialAnimation {
        running: root.active
        loops: Animation.Infinite

        PauseAnimation {
            duration: 110
        }

        NumberAnimation {
            target: core
            property: "opacity"
            to: 0.35
            duration: 980
            easing.type: Easing.InOutSine
        }

        PauseAnimation {
            duration: 120
        }

        NumberAnimation {
            target: core
            property: "opacity"
            to: 1.0
            duration: 1040
            easing.type: Easing.InOutSine
        }
    }
}
