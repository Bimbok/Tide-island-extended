import QtQuick
import QtQuick.Controls
import TideIsland 1.0

PagePanel {
    id: root

    readonly property string playerAction: "toggleExpandedPlayer"
    readonly property string controlAction: "toggleControlCenter"
    readonly property string clipboardAction: "toggleClipboard"
    readonly property var mouseButtonOptions: [
        { "label": "Left", "value": 1 },
        { "label": "Middle", "value": 2 },
        { "label": "Right", "value": 3 }
    ]
    readonly property var hoverActionOptions: [
        { "label": "Disabled", "value": 0 },
        { "label": "Music Player", "value": 1 },
        { "label": "Control Center", "value": 2 }
    ]

    property int revision: 0

    function normalizedButton(value, fallback) {
        const parsedValue = Number(value)
        if (parsedValue === 1 || parsedValue === 2 || parsedValue === 3)
            return parsedValue
        return fallback
    }

    function normalizedHoverAction(value) {
        const parsedValue = Number(value)
        if (parsedValue === 0 || parsedValue === 1 || parsedValue === 2)
            return parsedValue
        return 1
    }

    function normalizedAutoHideDelay(value) {
        const parsedValue = Number(value)
        if (isNaN(parsedValue))
            return 1000
        return Math.min(10000, Math.max(100, Math.round(parsedValue)))
    }

    function boolValue(key, fallback) {
        const value = ConfigStore.value(key, fallback)
        return value === true || value === "true"
    }

    function buttonForAction(actionName, fallback) {
        revision

        const primaryAction = String(ConfigStore.value("dynamicIslandPrimaryAction", root.playerAction))
        const secondaryAction = String(ConfigStore.value("dynamicIslandSecondaryAction", root.controlAction))
        const middleAction = String(ConfigStore.value("dynamicIslandMiddleAction", root.clipboardAction))

        if (primaryAction === actionName)
            return normalizedButton(ConfigStore.value("dynamicIslandPrimaryButton", fallback), fallback)
        if (secondaryAction === actionName)
            return normalizedButton(ConfigStore.value("dynamicIslandSecondaryButton", fallback), fallback)
        if (middleAction === actionName)
            return normalizedButton(ConfigStore.value("dynamicIslandMiddleButton", fallback), fallback)

        return fallback
    }

    function saveClickMappings(playerButton, controlButton, clipboardButton) {
        ConfigStore.setValue("dynamicIslandPrimaryAction", root.playerAction)
        ConfigStore.setValue("dynamicIslandPrimaryButton", playerButton)
        ConfigStore.setValue("dynamicIslandSecondaryAction", root.controlAction)
        ConfigStore.setValue("dynamicIslandSecondaryButton", controlButton)
        ConfigStore.setValue("dynamicIslandMiddleAction", root.clipboardAction)
        ConfigStore.setValue("dynamicIslandMiddleButton", clipboardButton)
        ConfigStore.save()
        revision += 1
    }

    function setButtonForAction(actionName, button) {
        let playerButton = buttonForAction(root.playerAction, 1)
        let controlButton = buttonForAction(root.controlAction, 3)
        let clipboardButton = buttonForAction(root.clipboardAction, 2)

        const oldButton = (actionName === root.playerAction) ? playerButton
                        : (actionName === root.controlAction) ? controlButton
                        : clipboardButton

        if (actionName === root.playerAction) {
            playerButton = button
            if (controlButton === button)
                controlButton = oldButton
            else if (clipboardButton === button)
                clipboardButton = oldButton
        } else if (actionName === root.controlAction) {
            controlButton = button
            if (playerButton === button)
                playerButton = oldButton
            else if (clipboardButton === button)
                clipboardButton = oldButton
        } else if (actionName === root.clipboardAction) {
            clipboardButton = button
            if (playerButton === button)
                playerButton = oldButton
            else if (controlButton === button)
                controlButton = oldButton
        }

        saveClickMappings(playerButton, controlButton, clipboardButton)
    }

    function hoverActionValue() {
        revision
        return normalizedHoverAction(ConfigStore.value("hoverExpandAction", 1))
    }

    function setHoverAction(value) {
        ConfigStore.setValue("hoverExpandAction", value)
        ConfigStore.save()
        revision += 1
    }

    function islandAutoHideEnabled() {
        revision
        return boolValue("islandAutoHideEnabled", true)
    }

    function setIslandAutoHideEnabled(enabled) {
        ConfigStore.setValue("islandAutoHideEnabled", enabled)
        ConfigStore.save()
        revision += 1
    }

    function islandShowWorkspaceOnAutoHide() {
        return boolValue("islandShowWorkspaceOnAutoHide", true)
    }

    function setIslandShowWorkspaceOnAutoHide(enabled) {
        ConfigStore.setValue("islandShowWorkspaceOnAutoHide", enabled)
        ConfigStore.save()
    }

    function islandAutoHideDelayMs() {
        revision
        return normalizedAutoHideDelay(ConfigStore.value("islandAutoHideDelayMs", 1000))
    }

    function hideDelaySecondsText() {
        const seconds = islandAutoHideDelayMs() / 1000
        if (Math.abs(seconds - Math.round(seconds)) < 0.001)
            return String(Math.round(seconds))
        return String(Math.round(seconds * 10) / 10)
    }

    function saveCustomHideDelay(value) {
        const parsedValue = Number(String(value).trim())
        const seconds = isNaN(parsedValue) ? islandAutoHideDelayMs() / 1000 : parsedValue
        const boundedSeconds = Math.min(10, Math.max(0.1, seconds))
        const delayMs = normalizedAutoHideDelay(boundedSeconds * 1000)
        ConfigStore.setValue("islandAutoHideDelayMs", delayMs)
        ConfigStore.save()
        revision += 1
        return delayMs / 1000
    }

    function autoExpandOnTrackChange() {
        revision
        return !boolValue("disableAutoExpandOnTrackChange", false)
    }

    function setAutoExpandOnTrackChange(enabled) {
        ConfigStore.setValue("disableAutoExpandOnTrackChange", !enabled)
        ConfigStore.save()
        revision += 1
    }

    function lyricsCavaEnabled() {
        revision
        return boolValue("lyricsCavaEnabled", true)
    }

    function setLyricsCavaEnabled(enabled) {
        ConfigStore.setValue("lyricsCavaEnabled", enabled)
        ConfigStore.save()
        revision += 1
    }

    function privacyCameraBubbleEnabled() {
        revision
        return boolValue("privacyCameraBubbleEnabled", true)
    }

    function setPrivacyCameraBubbleEnabled(enabled) {
        ConfigStore.setValue("privacyCameraBubbleEnabled", enabled)
        ConfigStore.save()
        revision += 1
    }

    function privacyMicBubbleEnabled() {
        revision
        return boolValue("privacyMicBubbleEnabled", true)
    }

    function setPrivacyMicBubbleEnabled(enabled) {
        ConfigStore.setValue("privacyMicBubbleEnabled", enabled)
        ConfigStore.save()
        revision += 1
    }

    Flickable {
        id: scroller

        anchors.fill: parent
        clip: true
        contentWidth: width
        contentHeight: content.height
        boundsBehavior: Flickable.StopAtBounds
        boundsMovement: Flickable.StopAtBounds
        interactive: false

        WheelHandler {
            target: null
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

            onWheel: function(event) {
                const rawDelta = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y / 120 * 64
                const maxY = Math.max(0, scroller.contentHeight - scroller.height)
                scroller.contentY = Math.max(0, Math.min(maxY, scroller.contentY - rawDelta))
                event.accepted = true
            }
        }

        Item {
            id: content

            width: scroller.width
            height: privacyPanel.y + privacyPanel.height + 40

            Text {
                id: title

                text: "Interaction"
                x: 60
                y: 50
                color: Theme.textColor
                font.family: Theme.titleFontFamily
                font.pixelSize: 30
            }

            Text {
                id: clickTitle

                text: "Click"
                anchors.top: title.bottom
                anchors.topMargin: 40
                anchors.left: parent.left
                anchors.leftMargin: 32
                anchors.right: parent.right
                anchors.rightMargin: 40
                color: Theme.textColor
                font.family: Theme.titleFontFamily
                font.pixelSize: 23
            }

            Rectangle {
                id: clickPanel

                color: Theme.cardBgColor
                radius: 16
                border.width: 1
                border.color: Theme.splitLineColor
                anchors.top: clickTitle.bottom
                anchors.topMargin: 15
                anchors.left: parent.left
                anchors.leftMargin: 30
                anchors.right: parent.right
                anchors.rightMargin: 40
                height: clickColumn.implicitHeight + 30

                Column {
                    id: clickColumn

                    anchors.top: parent.top
                    anchors.topMargin: 15
                    anchors.left: parent.left
                    anchors.leftMargin: 18
                    anchors.right: parent.right
                    anchors.rightMargin: 18
                    spacing: 15

                    ActionButtonRow {
                        title: "Music Player"
                        description: "Mouse button that toggles the player"
                        actionName: root.playerAction
                        fallbackButton: 1
                        width: parent.width
                    }

                    ConfigSplitLine { width: parent.width }

                    ActionButtonRow {
                        title: "Control Center"
                        description: "Mouse button that toggles the control center"
                        actionName: root.controlAction
                        fallbackButton: 3
                        width: parent.width
                    }

                    ConfigSplitLine { width: parent.width }

                    ActionButtonRow {
                        title: "Clipboard History"
                        description: "Mouse button that toggles clipboard history"
                        actionName: root.clipboardAction
                        fallbackButton: 2
                        width: parent.width
                    }
                }
            }

            Text {
                id: hoverTitle

                text: "Hover"
                anchors.top: clickPanel.bottom
                anchors.topMargin: 34
                anchors.left: parent.left
                anchors.leftMargin: 32
                anchors.right: parent.right
                anchors.rightMargin: 40
                color: Theme.textColor
                font.family: Theme.titleFontFamily
                font.pixelSize: 23
            }

            Rectangle {
                id: hoverPanel

                color: Theme.cardBgColor
                radius: 16
                border.width: 1
                border.color: Theme.splitLineColor
                anchors.top: hoverTitle.bottom
                anchors.topMargin: 15
                anchors.left: parent.left
                anchors.leftMargin: 30
                anchors.right: parent.right
                anchors.rightMargin: 40
                height: hoverColumn.implicitHeight + 30

                Column {
                    id: hoverColumn

                    anchors.top: parent.top
                    anchors.topMargin: 15
                    anchors.left: parent.left
                    anchors.leftMargin: 18
                    anchors.right: parent.right
                    anchors.rightMargin: 18
                    spacing: 15

                    HoverActionRow {
                        width: parent.width
                    }

                    ConfigSplitLine { width: parent.width }

                    ConfigSwitchRow {
                        title: "Auto Hide"
                        description: "Hide the island until the pointer reaches the top edge"
                        useCustomState: true
                        customChecked: root.islandAutoHideEnabled()
                        width: parent.width
                        onSwitchToggled: function(checked) { root.setIslandAutoHideEnabled(checked) }
                    }

                    ShowWorkspaceAutoHideRow {
                        width: parent.width
                    }

                    ConfigSplitLine { width: parent.width }

                    HideDelayRow {
                        width: parent.width
                    }
                }
            }

            Text {
                id: playerTitle

                text: "Player"
                anchors.top: hoverPanel.bottom
                anchors.topMargin: 34
                anchors.left: parent.left
                anchors.leftMargin: 32
                anchors.right: parent.right
                anchors.rightMargin: 40
                color: Theme.textColor
                font.family: Theme.titleFontFamily
                font.pixelSize: 23
            }

            Rectangle {
                id: playerPanel

                color: Theme.cardBgColor
                radius: 16
                border.width: 1
                border.color: Theme.splitLineColor
                anchors.top: playerTitle.bottom
                anchors.topMargin: 15
                anchors.left: parent.left
                anchors.leftMargin: 30
                anchors.right: parent.right
                anchors.rightMargin: 40
                height: playerColumn.implicitHeight + 30

                Column {
                    id: playerColumn

                    anchors.top: parent.top
                    anchors.topMargin: 15
                    anchors.left: parent.left
                    anchors.leftMargin: 18
                    anchors.right: parent.right
                    anchors.rightMargin: 18
                    spacing: 15

                    ConfigSwitchRow {
                        title: "Auto Expand Player"
                        description: "Open the music player when the current track changes"
                        useCustomState: true
                        customChecked: root.autoExpandOnTrackChange()
                        width: parent.width
                        onSwitchToggled: function(checked) { root.setAutoExpandOnTrackChange(checked) }
                    }

                    ConfigSplitLine { width: parent.width }

                    ConfigSwitchRow {
                        title: "Lyrics Capsule Cava"
                        description: "Show audio visualizer bars in the lyrics showing capsule"
                        useCustomState: true
                        customChecked: root.lyricsCavaEnabled()
                        width: parent.width
                        onSwitchToggled: function(checked) { root.setLyricsCavaEnabled(checked) }
                    }
                }
            }

            Text {
                id: privacyTitle

                text: "Privacy Indicators"
                anchors.top: playerPanel.bottom
                anchors.topMargin: 34
                anchors.left: parent.left
                anchors.leftMargin: 32
                anchors.right: parent.right
                anchors.rightMargin: 40
                color: Theme.textColor
                font.family: Theme.titleFontFamily
                font.pixelSize: 23
            }

            Rectangle {
                id: privacyPanel

                color: Theme.cardBgColor
                radius: 16
                border.width: 1
                border.color: Theme.splitLineColor
                anchors.top: privacyTitle.bottom
                anchors.topMargin: 15
                anchors.left: parent.left
                anchors.leftMargin: 30
                anchors.right: parent.right
                anchors.rightMargin: 40
                height: privacyColumn.implicitHeight + 30

                Column {
                    id: privacyColumn

                    anchors.top: parent.top
                    anchors.topMargin: 15
                    anchors.left: parent.left
                    anchors.leftMargin: 18
                    anchors.right: parent.right
                    anchors.rightMargin: 18
                    spacing: 15

                    ConfigSwitchRow {
                        title: "Camera Bubble"
                        description: "Show camera indicator bubble on the island when in use"
                        useCustomState: true
                        customChecked: root.privacyCameraBubbleEnabled()
                        width: parent.width
                        onSwitchToggled: function(checked) { root.setPrivacyCameraBubbleEnabled(checked) }
                    }

                    ConfigSplitLine { width: parent.width }

                    ConfigSwitchRow {
                        title: "Microphone Bubble"
                        description: "Show microphone indicator bubble on the island when in use"
                        useCustomState: true
                        customChecked: root.privacyMicBubbleEnabled()
                        width: parent.width
                        onSwitchToggled: function(checked) { root.setPrivacyMicBubbleEnabled(checked) }
                    }
                }
            }
        }
    }

    component ActionButtonRow: Item {
        id: row

        property string title: ""
        property string description: ""
        property string actionName: ""
        property int fallbackButton: 1

        height: 49

        Text {
            id: rowTitle

            text: row.title
            anchors.left: parent.left
            anchors.top: parent.top
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 18
        }

        Text {
            text: row.description
            anchors.left: rowTitle.left
            anchors.top: rowTitle.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - buttonGroup.width - 28)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }

        ButtonGroup {
            id: buttonGroup

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            options: root.mouseButtonOptions
            selectedValue: root.buttonForAction(row.actionName, row.fallbackButton)

            onSelected: function(value) {
                root.setButtonForAction(row.actionName, value)
            }
        }
    }

    component HoverActionRow: Item {
        id: row

        height: 49

        Text {
            id: rowTitle

            text: "Hover Expand"
            anchors.left: parent.left
            anchors.top: parent.top
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 18
        }

        Text {
            text: "Choose what opens when the island is hovered"
            anchors.left: rowTitle.left
            anchors.top: rowTitle.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - hoverGroup.width - 28)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }

        ButtonGroup {
            id: hoverGroup

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            options: root.hoverActionOptions
            selectedValue: root.hoverActionValue()

            onSelected: function(value) {
                root.setHoverAction(value)
            }
        }
    }

component ShowWorkspaceAutoHideRow: Item {
        id: row
        height: 49

        enabled: root.islandAutoHideEnabled()
        opacity: enabled ? 1.0 : 0.4

        Text {
            id: rowTitle
            text: "Show Workspace Change"
            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.top: parent.top
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 16
        }

        Text {
            text: "Show pop-up when island is auto-hidden"
            anchors.left: rowTitle.left
            anchors.top: rowTitle.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - workspaceSwitch.width - 52)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 13
        }

        ConfigSwitch {
            id: workspaceSwitch
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            
            Component.onCompleted: checked = root.islandShowWorkspaceOnAutoHide()

            onToggled: function(checkedValue) {
                root.setIslandShowWorkspaceOnAutoHide(checkedValue)
                checked = checkedValue 
            }
        }
    }

    component HideDelayRow: Item {
        id: row

        height: 49

        Text {
            id: rowTitle

            text: "Hide Delay"
            anchors.left: parent.left
            anchors.top: parent.top
            color: Theme.textColor
            font.family: Theme.textFontFamily
            font.pixelSize: 18
        }

        Text {
            text: "Delay after the pointer leaves the island"
            anchors.left: rowTitle.left
            anchors.top: rowTitle.bottom
            anchors.topMargin: 5
            width: Math.max(80, parent.width - delayControls.width - 28)
            color: Theme.subtleTextColor
            elide: Text.ElideRight
            font.family: Theme.textFontFamily
            font.pixelSize: 14
        }

        Row {
            id: delayControls

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            ConfigTextField {
                id: delayField

                width: 72
                height: 36
                textPixelSize: 14
                placeholderText: "1"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                validator: DoubleValidator {
                    bottom: 0.1
                    top: 10
                    decimals: 1
                    notation: DoubleValidator.StandardNotation
                }

                Component.onCompleted: text = root.hideDelaySecondsText()
                onAccepted: row.commitCustomDelay()
                onEditingFinished: row.commitCustomDelay()
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "s"
                color: Theme.subtleTextColor
                font.family: Theme.textFontFamily
                font.pixelSize: 14
            }
        }

        function commitCustomDelay() {
            delayField.text = String(root.saveCustomHideDelay(delayField.text))
        }
    }

    component ButtonGroup: Row {
        id: group

        signal selected(int value)

        property var options: []
        property int selectedValue: -1

        width: implicitWidth
        height: implicitHeight
        spacing: 6

        Repeater {
            model: group.options

            Rectangle {
                id: option

                property bool selectedState: group.selectedValue === modelData.value

                width: Math.max(74, optionText.implicitWidth + 24)
                height: 36
                radius: 7
                color: selectedState ? Theme.cardBgColor
                                     : optionMouse.pressed ? Theme.controlPressedColor
                                                           : Theme.componentBgColor
                border.width: 1
                border.color: Theme.inputBorderColor

                Behavior on color {
                    ColorAnimation { duration: Theme.animationDuration }
                }

                Behavior on border.color {
                    ColorAnimation { duration: Theme.animationDuration }
                }

                Text {
                    id: optionText

                    anchors.centerIn: parent
                    text: modelData.label
                    color: option.selectedState ? Theme.textColor : Theme.secondaryTextColor
                    font.family: Theme.textFontFamily
                    font.pixelSize: 14
                    font.weight: option.selectedState ? Font.DemiBold : Font.Normal
                }

                MouseArea {
                    id: optionMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    onClicked: group.selected(modelData.value)
                }
            }
        }
    }
}
