#include "CameraController.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimeZone>

class CameraControllerTests final : public QObject {
    Q_OBJECT

private slots:
    void initialStateDefaults()
    {
        CameraController controller;

        QCOMPARE(controller.mirrorPreview(), true);
        QCOMPARE(controller.mode(), QStringLiteral("photo"));
        QCOMPARE(controller.timerSeconds(), 0);
        QCOMPARE(controller.countdownRemaining(), 0);
        QCOMPARE(controller.active(), false);
        QCOMPARE(controller.recording(), false);
        QCOMPARE(controller.paused(), false);
        QCOMPARE(controller.micEnabled(), true);
        QCOMPARE(controller.durationMs(), qint64(0));
        QCOMPARE(controller.durationFormatted(), QStringLiteral("00:00"));
        QVERIFY(controller.photosDir().endsWith(QStringLiteral("/TideIsland")));
        QVERIFY(controller.videosDir().endsWith(QStringLiteral("/TideIsland")));
        QCOMPARE(CameraController::instance(), &controller);
    }

    void modeAndMirrorTransitions()
    {
        CameraController controller;
        QSignalSpy modeSpy(&controller, &CameraController::modeChanged);
        QSignalSpy mirrorSpy(&controller, &CameraController::mirrorPreviewChanged);

        controller.setMode(QStringLiteral("video"));
        QCOMPARE(controller.mode(), QStringLiteral("video"));
        QCOMPARE(modeSpy.count(), 1);

        controller.setMode(QStringLiteral("  VIDEO "));
        QCOMPARE(controller.mode(), QStringLiteral("video"));
        QCOMPARE(modeSpy.count(), 1);

        controller.setMode(QStringLiteral("unknown"));
        QCOMPARE(controller.mode(), QStringLiteral("photo"));
        QCOMPARE(modeSpy.count(), 2);

        controller.setMirrorPreview(false);
        QCOMPARE(controller.mirrorPreview(), false);
        QCOMPARE(mirrorSpy.count(), 1);

        controller.toggleMirrorPreview();
        QCOMPARE(controller.mirrorPreview(), true);
        QCOMPARE(mirrorSpy.count(), 2);
    }

    void timerCyclingAndNormalization()
    {
        CameraController controller;
        QSignalSpy timerSpy(&controller, &CameraController::timerSecondsChanged);

        controller.cycleTimer();
        QCOMPARE(controller.timerSeconds(), 3);
        controller.cycleTimer();
        QCOMPARE(controller.timerSeconds(), 5);
        controller.cycleTimer();
        QCOMPARE(controller.timerSeconds(), 0);
        QCOMPARE(timerSpy.count(), 3);

        controller.setTimerSeconds(3);
        controller.setTimerSeconds(99);
        QCOMPARE(controller.timerSeconds(), 0);
        controller.cancelCountdown();
        QCOMPARE(controller.countdownRemaining(), 0);
    }

    void micToggle()
    {
        CameraController controller;
        QSignalSpy micSpy(&controller, &CameraController::micEnabledChanged);

        controller.toggleMic();
        QCOMPARE(controller.micEnabled(), false);
        QCOMPARE(micSpy.count(), 1);

        controller.setMicEnabled(true);
        QCOMPARE(controller.micEnabled(), true);
        QCOMPARE(micSpy.count(), 2);
    }

    void fileNamingAndCollisionHandling()
    {
        const QDateTime ts(QDate(2026, 12, 27), QTime(10, 22, 46), QTimeZone::utc());

        QCOMPARE(CameraController::buildMediaFileName(QStringLiteral("IMG"), QStringLiteral("jpg"), ts),
                 QStringLiteral("IMG_20261227_102246.jpg"));
        QCOMPARE(CameraController::buildMediaFileName(QStringLiteral("VID"), QStringLiteral(".mp4"), ts),
                 QStringLiteral("VID_20261227_102246.mp4"));

        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        CameraController controller;
        const QString photosPath = tempDir.filePath(QStringLiteral("photos"));
        const QString videosPath = tempDir.filePath(QStringLiteral("videos"));
        controller.setPhotosDir(photosPath);
        controller.setVideosDir(videosPath);

        const QString firstPhoto = controller.buildPhotoFilePath(ts);
        QCOMPARE(QFileInfo(firstPhoto).fileName(), QStringLiteral("IMG_20261227_102246.jpg"));
        QCOMPARE(QFileInfo(firstPhoto).absolutePath(), photosPath);

        QVERIFY(QDir().mkpath(photosPath));
        QFile existing(firstPhoto);
        QVERIFY(existing.open(QIODevice::WriteOnly));
        existing.write("x");
        existing.close();

        const QString secondPhoto = controller.buildPhotoFilePath(ts);
        QCOMPARE(QFileInfo(secondPhoto).fileName(), QStringLiteral("IMG_20261227_102246_1.jpg"));

        const QString videoPath = controller.buildVideoFilePath(ts);
        QCOMPARE(QFileInfo(videoPath).fileName(), QStringLiteral("VID_20261227_102246.mp4"));
        QCOMPARE(QFileInfo(videoPath).absolutePath(), videosPath);
    }

    void durationFormatting()
    {
        QCOMPARE(CameraController::formatDuration(-500), QStringLiteral("00:00"));
        QCOMPARE(CameraController::formatDuration(0), QStringLiteral("00:00"));
        QCOMPARE(CameraController::formatDuration(59000), QStringLiteral("00:59"));
        QCOMPARE(CameraController::formatDuration(65000), QStringLiteral("01:05"));
        QCOMPARE(CameraController::formatDuration(3661000), QStringLiteral("1:01:01"));
    }

    void safeHandlingWithoutCameraOrInvalidDevice()
    {
        CameraController controller;
        const QString originalCam = controller.selectedVideoDeviceId();
        const QString originalMic = controller.selectedAudioDeviceId();

        controller.setVideoDevice(QStringLiteral("nonexistent-camera-id"));
        QCOMPARE(controller.selectedVideoDeviceId(), originalCam);
        controller.setAudioDevice(QStringLiteral("nonexistent-mic-id"));
        QCOMPARE(controller.selectedAudioDeviceId(), originalMic);

        if (!controller.hasCamera()) {
            QSignalSpy errorSpy(&controller, &CameraController::errorOccurred);
            controller.open();
            QCOMPARE(controller.active(), false);
            QVERIFY(!controller.errorMessage().isEmpty());
            QVERIFY(errorSpy.count() >= 1);

            controller.capturePhoto();
            controller.startRecording();
            QCOMPARE(controller.recording(), false);
        }

        controller.togglePauseRecording();
        controller.stopRecording();
        controller.close();
        QCOMPARE(controller.active(), false);
    }
};

QTEST_MAIN(CameraControllerTests)
#include "camera_controller_tests.moc"
