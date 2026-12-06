import QtQuick
import TideIsland 1.0

Item {
    id: control

    signal toggled(bool checked)

    property bool checked: false

    width: 48
    height: 26

    Rectangle {
        id: track

        anchors.centerIn: parent
        width: 40
        height: 24
        radius: 12
        color: control.checked ? Theme.accentColor : Theme.componentBgColor
        border.width: 1
        border.color: control.checked ? Theme.accentColor : Theme.inputBorderColor

        Behavior on color {
            ColorAnimation {
                duration: 180
                easing.type: Easing.InOutQuad
            }
        }
    }

    Rectangle {
        id: knob

        width: 18
        height: 18
        radius: 9
        x: control.checked ? 22 : 6
        y: 3
        color: Theme.cardBgColor
        border.width: 0

        Behavior on x {
            NumberAnimation {
                duration: 180
                easing.type: Easing.InOutQuad
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: {
            control.checked = !control.checked;
            control.toggled(control.checked);
        }
    }
}
