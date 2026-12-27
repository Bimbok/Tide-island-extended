import QtQuick
import IslandBackend

Rectangle {
    id: root

    signal clicked()

    property string icon: ""
    property string iconFontFamily: ""
    property int buttonSize: 40
    property int iconSize: 13
    property bool active: false
    property bool danger: false
    property bool clickable: true

    property color normalColor: StyleTokens.module
    property color hoverColor: StyleTokens.moduleHover
    property color activeColor: StyleTokens.withAlpha(StyleTokens.accent, 0.24)
    property color dangerColor: StyleTokens.withAlpha(StyleTokens.danger, 0.20)

    property color normalBorderColor: StyleTokens.surfaceBorder
    property color hoverBorderColor: StyleTokens.withAlpha(StyleTokens.white, 0.25)
    property color activeBorderColor: StyleTokens.accent
    property color dangerBorderColor: StyleTokens.danger

    property color normalIconColor: StyleTokens.textPrimary
    property color activeIconColor: StyleTokens.accent
    property color dangerIconColor: StyleTokens.danger

    implicitWidth: buttonSize
    implicitHeight: buttonSize
    width: buttonSize
    height: buttonSize
    radius: height / 2

    color: root.danger
        ? root.dangerColor
        : (root.active
            ? root.activeColor
            : (root.clickable && mouseArea.containsMouse ? root.hoverColor : root.normalColor))
    border.width: 1
    border.color: root.danger
        ? root.dangerBorderColor
        : (root.active
            ? root.activeBorderColor
            : (root.clickable && mouseArea.containsMouse ? root.hoverBorderColor : root.normalBorderColor))
    scale: root.clickable && mouseArea.pressed ? 0.93 : 1.0

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }
    Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }

    Text {
        anchors.centerIn: parent
        text: root.icon
        font.family: root.iconFontFamily
        font.pixelSize: root.iconSize
        color: root.danger
            ? root.dangerIconColor
            : (root.active ? root.activeIconColor : root.normalIconColor)

        Behavior on color { ColorAnimation { duration: 120 } }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        enabled: root.clickable
        hoverEnabled: root.clickable
        cursorShape: root.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
