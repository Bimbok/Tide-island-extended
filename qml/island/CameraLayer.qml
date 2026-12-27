import QtQuick
import QtMultimedia
import Qt5Compat.GraphicalEffects
import IslandBackend
import "../common"

FocusScope {
    id: root

    signal closeRequested()

    property bool showCondition: false
    property string iconFontFamily: UserConfig.iconFontFamily
    property string textFontFamily: UserConfig.textFontFamily
    property string heroFontFamily: UserConfig.heroFontFamily

    readonly property var camera: CameraController
    readonly property bool hasCamera: camera ? camera.hasCamera : false
    readonly property bool cameraActive: camera ? camera.active : false
    readonly property bool isVideoMode: camera && camera.mode === "video"
    readonly property bool isRecording: camera ? camera.recording : false
    readonly property bool isPaused: camera ? camera.paused : false
    readonly property bool micEnabled: camera ? camera.micEnabled : true
    readonly property bool mirrorPreview: camera ? camera.mirrorPreview : true
    readonly property int timerSeconds: camera ? camera.timerSeconds : 0
    readonly property int countdownRemaining: camera ? camera.countdownRemaining : 0
    readonly property string errorMessage: camera ? camera.errorMessage : ""
    readonly property string lastCapturePath: camera ? camera.lastCapturePath : ""
    readonly property bool lastCaptureIsVideo: {
        const lower = lastCapturePath.toLowerCase();
        return lower.endsWith(".mp4") || lower.endsWith(".mkv") || lower.endsWith(".webm") || lower.endsWith(".mov");
    }
    readonly property int videoDeviceCount: camera && camera.videoDevices ? camera.videoDevices.length : 0
    readonly property string currentDeviceLabel: {
        if (!camera || !camera.videoDevices)
            return "";
        for (let i = 0; i < camera.videoDevices.length; ++i) {
            const dev = camera.videoDevices[i];
            if (dev && dev.id === camera.selectedVideoDeviceId)
                return dev.description || "Camera";
        }
        return camera.videoDevices.length > 0 ? (camera.videoDevices[0].description || "Camera") : "";
    }

    readonly property real contentWidth: 440
    readonly property real contentHeight: 380

    focus: root.showCondition
    activeFocusOnTab: true
    anchors.fill: parent
    clip: true

    opacity: root.showCondition ? 1 : 0
    Behavior on opacity {
        NumberAnimation {
            duration: StyleTokens.durationStandard
            easing.type: Easing.InOutQuad
        }
    }

    function syncPreviewLifecycle() {
        if (!root.camera)
            return;

        if (root.visible && root.showCondition) {
            root.camera.setVideoSink(viewfinder.videoSink);
            root.camera.open();
            root.forceActiveFocus();
        } else {
            root.camera.stopPreview();
            if (root.camera.videoSink === viewfinder.videoSink)
                root.camera.setVideoSink(null);
        }
    }

    Component.onCompleted: {
        syncPreviewLifecycle();
    }

    onVisibleChanged: {
        syncPreviewLifecycle();
    }

    onShowConditionChanged: {
        syncPreviewLifecycle();
    }

    Component.onDestruction: {
        if (root.camera) {
            root.camera.stopPreview();
            if (root.camera.videoSink === viewfinder.videoSink)
                root.camera.setVideoSink(null);
        }
    }

    Keys.onEscapePressed: function(event) {
        if (root.countdownRemaining > 0 && root.camera) {
            root.camera.cancelCountdown();
        } else {
            root.closeRequested();
        }
        event.accepted = true;
    }

    Connections {
        target: root.camera
        function onShutterFlashRequested() {
            shutterFlashAnim.restart();
        }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        // Rounded Viewfinder Container
        Rectangle {
            id: viewfinderFrame
            width: parent.width
            height: parent.height - modeBarRow.height - bottomControls.height - 20
            radius: 20
            color: StyleTokens.black
            antialiasing: true
            clip: true

            Rectangle {
                id: viewfinderMask
                anchors.fill: parent
                radius: viewfinderFrame.radius
                color: StyleTokens.white
                antialiasing: true
                visible: false
                layer.enabled: root.showCondition
            }

            Item {
                id: viewfinderMaskedContent
                anchors.fill: parent
                layer.enabled: root.showCondition
                layer.smooth: true
                layer.effect: OpacityMask {
                    maskSource: viewfinderMask
                }

                VideoOutput {
                    id: viewfinder
                    anchors.fill: parent
                    fillMode: VideoOutput.PreserveAspectCrop
                    visible: root.hasCamera
                    transform: Scale {
                        origin.x: viewfinder.width / 2
                        xScale: root.mirrorPreview ? -1 : 1
                    }
                }

                // Subtle Shutter Flash Overlay
                Rectangle {
                    id: shutterFlash
                    anchors.fill: parent
                    color: StyleTokens.white
                    opacity: 0
                    visible: opacity > 0.001

                    SequentialAnimation {
                        id: shutterFlashAnim
                        NumberAnimation {
                            target: shutterFlash
                            property: "opacity"
                            from: 0
                            to: 0.78
                            duration: 55
                            easing.type: Easing.OutQuad
                        }
                        NumberAnimation {
                            target: shutterFlash
                            property: "opacity"
                            from: 0.78
                            to: 0
                            duration: 185
                            easing.type: Easing.OutCubic
                        }
                    }
                }
            }

            // Empty / Error State
            Item {
                anchors.fill: parent
                visible: !root.hasCamera || (!root.cameraActive && root.errorMessage.length > 0)

                Rectangle {
                    anchors.fill: parent
                    radius: viewfinderFrame.radius
                    antialiasing: true
                    color: StyleTokens.withAlpha(StyleTokens.panel, 0.92)
                }

                Column {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 48, 280)
                    spacing: 10

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "\uf030"
                        font.family: root.iconFontFamily
                        font.pixelSize: 28
                        color: StyleTokens.textMuted
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: root.errorMessage.length > 0
                            ? root.errorMessage
                            : (root.hasCamera ? "Starting camera..." : "No camera detected")
                        font.family: root.textFontFamily
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        color: StyleTokens.textPrimary
                    }

                    ActionPill {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Retry"
                        icon: "\uf021"
                        iconFontFamily: root.iconFontFamily
                        textFontFamily: root.textFontFamily
                        visible: !root.hasCamera || root.errorMessage.length > 0
                        onClicked: {
                            if (root.camera) {
                                root.camera.refreshDevices();
                                root.camera.open();
                            }
                        }
                    }
                }
            }

            // Crisp Rounded Border Overlay
            Rectangle {
                anchors.fill: parent
                z: 10
                radius: viewfinderFrame.radius
                color: StyleTokens.transparent
                border.width: 1
                border.color: root.isRecording
                    ? StyleTokens.withAlpha(StyleTokens.danger, 0.55)
                    : StyleTokens.surfaceBorder
                antialiasing: true

                Behavior on border.color {
                    ColorAnimation { duration: 180 }
                }
            }

            // Countdown Overlay
            Rectangle {
                anchors.centerIn: parent
                width: 76
                height: 76
                radius: 38
                color: StyleTokens.withAlpha(StyleTokens.black, 0.58)
                border.width: 2
                border.color: StyleTokens.withAlpha(StyleTokens.white, 0.85)
                visible: root.countdownRemaining > 0

                Text {
                    anchors.centerIn: parent
                    text: String(root.countdownRemaining)
                    font.family: root.heroFontFamily
                    font.pixelSize: 38
                    font.weight: Font.Bold
                    color: StyleTokens.white
                }
            }

            // Live Recording Indicator Pill (Top Left)
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.topMargin: 10
                anchors.leftMargin: 10
                visible: root.isRecording
                height: 26
                width: recBadgeRow.implicitWidth + 18
                radius: 13
                color: StyleTokens.withAlpha(StyleTokens.black, 0.62)
                border.width: 1
                border.color: StyleTokens.withAlpha(StyleTokens.danger, 0.55)

                Row {
                    id: recBadgeRow
                    anchors.centerIn: parent
                    spacing: 6

                    RecordingIndicator {
                        anchors.verticalCenter: parent.verticalCenter
                        active: root.isRecording && !root.isPaused
                        dotSize: 7
                        dotColor: StyleTokens.danger
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.isPaused
                            ? "PAUSED " + (root.camera ? root.camera.durationFormatted : "00:00")
                            : (root.camera ? root.camera.durationFormatted : "00:00")
                        font.family: root.textFontFamily
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        color: StyleTokens.white
                    }
                }
            }

            // Top Overlay Bar (Right-aligned controls + device switcher)
            Item {
                id: topOverlayBar
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 10
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                height: 30

                // Camera Switcher Pill (reusing ActionPill)
                ActionPill {
                    id: devicePill
                    visible: root.videoDeviceCount > 1 && !root.isRecording
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    height: 28
                    fontSize: 11
                    iconSize: 10
                    horizontalPadding: 9
                    maxLabelWidth: 126
                    icon: "\uf021"
                    text: root.currentDeviceLabel
                    iconFontFamily: root.iconFontFamily
                    textFontFamily: root.textFontFamily
                    inactiveColor: StyleTokens.withAlpha(StyleTokens.black, 0.52)
                    hoverColor: StyleTokens.withAlpha(StyleTokens.black, 0.72)
                    inactiveBorderColor: StyleTokens.withAlpha(StyleTokens.white, 0.18)
                    inactiveTextColor: StyleTokens.white
                    onClicked: {
                        if (root.camera)
                            root.camera.cycleVideoDevice();
                    }
                }

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    // Mirror Toggle (reusing IconCircleButton)
                    IconCircleButton {
                        buttonSize: 28
                        iconSize: 11
                        icon: "\uf07e"
                        iconFontFamily: root.iconFontFamily
                        active: root.mirrorPreview
                        normalColor: StyleTokens.withAlpha(StyleTokens.black, 0.52)
                        hoverColor: StyleTokens.withAlpha(StyleTokens.black, 0.72)
                        activeColor: StyleTokens.withAlpha(StyleTokens.accent, 0.85)
                        normalBorderColor: StyleTokens.withAlpha(StyleTokens.white, 0.18)
                        normalIconColor: StyleTokens.white
                        activeIconColor: StyleTokens.textOnAccent
                        onClicked: {
                            if (root.camera)
                                root.camera.toggleMirrorPreview();
                        }
                    }

                    // Timer Pill (reusing ActionPill)
                    ActionPill {
                        visible: !root.isVideoMode
                        height: 28
                        fontSize: 11
                        iconSize: 10
                        horizontalPadding: 9
                        icon: "\uf017"
                        text: root.timerSeconds > 0 ? (root.timerSeconds + "s") : "Off"
                        active: root.timerSeconds > 0
                        iconFontFamily: root.iconFontFamily
                        textFontFamily: root.textFontFamily
                        inactiveColor: StyleTokens.withAlpha(StyleTokens.black, 0.52)
                        hoverColor: StyleTokens.withAlpha(StyleTokens.black, 0.72)
                        activeColor: StyleTokens.withAlpha(StyleTokens.accent, 0.85)
                        inactiveBorderColor: StyleTokens.withAlpha(StyleTokens.white, 0.18)
                        activeTextColor: StyleTokens.textOnAccent
                        inactiveTextColor: StyleTokens.white
                        onClicked: {
                            if (root.camera)
                                root.camera.cycleTimer();
                        }
                    }
                }
            }
        }

        // Mode Switcher (Photo / Video)
        Item {
            id: modeBarRow
            width: parent.width
            height: 30

            SegmentedTabBar {
                anchors.centerIn: parent
                width: 184
                height: 30
                enabled: !root.isRecording
                opacity: root.isRecording ? 0.55 : 1.0
                currentId: root.isVideoMode ? "video" : "photo"
                iconFontFamily: root.iconFontFamily
                textFontFamily: root.textFontFamily
                model: [
                    { id: "photo", label: "Photo", icon: "\uf030" },
                    { id: "video", label: "Video", icon: "\uf03d" }
                ]
                onTabSelected: function(id) {
                    if (root.camera)
                        root.camera.setMode(id);
                }
            }
        }

        // Bottom Controls Row
        Item {
            id: bottomControls
            width: parent.width
            height: 58

            // Left: Last Capture Thumbnail
            Rectangle {
                id: thumbTile
                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                width: 46
                height: 46
                radius: 12
                antialiasing: true
                color: StyleTokens.module
                opacity: root.lastCapturePath.length > 0 ? 1.0 : 0.45

                Rectangle {
                    id: thumbMask
                    anchors.fill: parent
                    radius: thumbTile.radius
                    color: StyleTokens.white
                    antialiasing: true
                    visible: false
                    layer.enabled: root.showCondition
                }

                Image {
                    anchors.fill: parent
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    visible: root.lastCapturePath.length > 0 && !root.lastCaptureIsVideo
                    source: (!root.lastCaptureIsVideo && root.lastCapturePath.length > 0)
                        ? ("file://" + root.lastCapturePath)
                        : ""
                    sourceSize: Qt.size(96, 96)
                    cache: false
                    layer.enabled: visible && status === Image.Ready
                    layer.smooth: true
                    layer.effect: OpacityMask {
                        maskSource: thumbMask
                    }
                }

                Rectangle {
                    anchors.fill: parent
                    z: 2
                    radius: thumbTile.radius
                    color: StyleTokens.transparent
                    border.width: 1
                    border.color: thumbMouse.containsMouse ? StyleTokens.accent : StyleTokens.surfaceBorder
                    antialiasing: true
                }

                Text {
                    anchors.centerIn: parent
                    visible: root.lastCapturePath.length === 0 || root.lastCaptureIsVideo
                    text: root.lastCaptureIsVideo ? "\uf03d" : "\uf03e"
                    font.family: root.iconFontFamily
                    font.pixelSize: 16
                    color: StyleTokens.textSecondary
                }

                MouseArea {
                    id: thumbMouse
                    anchors.fill: parent
                    enabled: root.lastCapturePath.length > 0
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.camera)
                            root.camera.openLastCapture();
                    }
                }
            }

            // Center: Circular Shutter / Record Button
            Item {
                id: shutterBtn
                anchors.centerIn: parent
                width: 56
                height: 56
                opacity: root.hasCamera ? 1.0 : 0.4

                // Outer ring
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: StyleTokens.transparent
                    border.width: 3
                    border.color: StyleTokens.white
                    scale: shutterMouse.pressed ? 0.93 : 1.0

                    Behavior on scale {
                        NumberAnimation { duration: 110; easing.type: Easing.OutCubic }
                    }
                }

                // Inner disk / recording square
                Rectangle {
                    anchors.centerIn: parent
                    width: root.isVideoMode && root.isRecording ? 22 : 44
                    height: width
                    radius: root.isVideoMode && root.isRecording ? 6 : width / 2
                    color: root.isVideoMode
                        ? StyleTokens.danger
                        : (root.countdownRemaining > 0 ? StyleTokens.danger : StyleTokens.white)
                    scale: shutterMouse.pressed ? 0.90 : 1.0

                    Behavior on width { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    Behavior on radius { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    Behavior on color { ColorAnimation { duration: 140 } }
                    Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }

                    Text {
                        anchors.centerIn: parent
                        visible: root.countdownRemaining > 0
                        text: "\uf00d"
                        font.family: root.iconFontFamily
                        font.pixelSize: 16
                        color: StyleTokens.white
                    }
                }

                MouseArea {
                    id: shutterMouse
                    anchors.fill: parent
                    enabled: root.hasCamera
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (!root.camera)
                            return;
                        if (root.isVideoMode)
                            root.camera.toggleRecording();
                        else
                            root.camera.capturePhoto();
                    }
                }
            }

            // Right: Video Mic Mute & Pause/Resume Controls
            Row {
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                visible: root.isVideoMode

                // Pause / Resume (shown while recording)
                IconCircleButton {
                    visible: root.isRecording
                    icon: root.isPaused ? "\uf04b" : "\uf04c"
                    iconFontFamily: root.iconFontFamily
                    active: root.isPaused
                    onClicked: {
                        if (root.camera)
                            root.camera.togglePauseRecording();
                    }
                }

                // Mic Toggle
                IconCircleButton {
                    icon: root.micEnabled ? "\uf130" : "\uf131"
                    iconFontFamily: root.iconFontFamily
                    danger: !root.micEnabled
                    onClicked: {
                        if (root.camera)
                            root.camera.toggleMic();
                    }
                }
            }
        }
    }
}
