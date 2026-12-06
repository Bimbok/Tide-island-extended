import QtQuick
import TideIsland 1.0

Item {
    id: row

    signal switchToggled(bool checked)

    property string title: ""
    property string description: ""
    property string keyName: ""
    property bool fallbackValue: false
    property bool blocked: false
    property bool useCustomState: false
    property bool customChecked: false

    enabled: !blocked
    opacity: blocked ? 0.46 : 1
    height: 49

    Behavior on opacity {
        NumberAnimation {
            duration: Theme.animationDuration
        }
    }

    Text {
        id: rowTitle

        text: row.title
        font.family: Theme.textFontFamily
        font.pixelSize: 18
        color: Theme.textColor
        anchors.left: parent.left
        anchors.top: parent.top
    }

    Text {
        text: row.description
        font.family: Theme.textFontFamily
        font.pixelSize: 14
        color: Theme.subtleTextColor
        anchors.left: rowTitle.left
        anchors.top: rowTitle.bottom
        anchors.topMargin: 5
        width: Math.max(80, parent.width - sw.width - 28)
        elide: Text.ElideRight
    }

    ConfigSwitch {
        id: sw

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        checked: row.useCustomState
            ? row.customChecked
            : (ConfigStore.value(row.keyName, row.fallbackValue) === undefined
                || ConfigStore.value(row.keyName, row.fallbackValue) === null
                ? row.fallbackValue
                : Boolean(ConfigStore.value(row.keyName, row.fallbackValue)))

        onToggled: function(checked) {
            if (row.keyName !== "" && !row.useCustomState) {
                ConfigStore.setValue(row.keyName, checked);
                ConfigStore.save();
            }
            row.switchToggled(checked);
        }
    }
}
