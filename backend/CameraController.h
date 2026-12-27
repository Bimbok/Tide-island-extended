#pragma once

#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVideoSink>
#include <QtQml/qqml.h>

class QAudioInput;
class QCamera;
class QImageCapture;
class QMediaCaptureSession;
class QMediaDevices;
class QMediaRecorder;

class CameraController final : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(CameraController)
    QML_SINGLETON

    Q_PROPERTY(QVariantList videoDevices READ videoDevices NOTIFY videoDevicesChanged FINAL)
    Q_PROPERTY(QVariantList audioDevices READ audioDevices NOTIFY audioDevicesChanged FINAL)
    Q_PROPERTY(QString selectedVideoDeviceId READ selectedVideoDeviceId NOTIFY selectedVideoDeviceIdChanged FINAL)
    Q_PROPERTY(QString selectedAudioDeviceId READ selectedAudioDeviceId NOTIFY selectedAudioDeviceIdChanged FINAL)
    Q_PROPERTY(QVideoSink *videoSink READ videoSink WRITE setVideoSink NOTIFY videoSinkChanged FINAL)
    Q_PROPERTY(bool mirrorPreview READ mirrorPreview WRITE setMirrorPreview NOTIFY mirrorPreviewChanged FINAL)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged FINAL)
    Q_PROPERTY(bool hasCamera READ hasCamera NOTIFY hasCameraChanged FINAL)
    Q_PROPERTY(bool isAvailable READ hasCamera NOTIFY hasCameraChanged FINAL)
    Q_PROPERTY(bool hasAudioInput READ hasAudioInput NOTIFY hasAudioInputChanged FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged FINAL)
    Q_PROPERTY(int timerSeconds READ timerSeconds WRITE setTimerSeconds NOTIFY timerSecondsChanged FINAL)
    Q_PROPERTY(int countdownRemaining READ countdownRemaining NOTIFY countdownRemainingChanged FINAL)
    Q_PROPERTY(QString lastCapturePath READ lastCapturePath NOTIFY lastCapturePathChanged FINAL)
    Q_PROPERTY(QString photosDir READ photosDir WRITE setPhotosDir NOTIFY photosDirChanged FINAL)
    Q_PROPERTY(QString videosDir READ videosDir WRITE setVideosDir NOTIFY videosDirChanged FINAL)
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged FINAL)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged FINAL)
    Q_PROPERTY(bool micEnabled READ micEnabled WRITE setMicEnabled NOTIFY micEnabledChanged FINAL)
    Q_PROPERTY(qint64 durationMs READ durationMs NOTIFY durationChanged FINAL)
    Q_PROPERTY(QString durationFormatted READ durationFormatted NOTIFY durationChanged FINAL)

public:
    explicit CameraController(QObject *parent = nullptr);
    ~CameraController() override;

    static CameraController *instance();
    static QString formatDuration(qint64 durationMs);
    static QString buildMediaFileName(const QString &prefix,
                                      const QString &extension,
                                      const QDateTime &timestamp = QDateTime::currentDateTime());

    QVariantList videoDevices() const;
    QVariantList audioDevices() const;
    QString selectedVideoDeviceId() const;
    QString selectedAudioDeviceId() const;
    QVideoSink *videoSink() const;
    bool mirrorPreview() const;
    bool active() const;
    bool hasCamera() const;
    bool hasAudioInput() const;
    QString errorMessage() const;
    QString mode() const;
    int timerSeconds() const;
    int countdownRemaining() const;
    QString lastCapturePath() const;
    QString photosDir() const;
    QString videosDir() const;
    bool recording() const;
    bool paused() const;
    bool micEnabled() const;
    qint64 durationMs() const;
    QString durationFormatted() const;

    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void setVideoDevice(const QString &id);
    Q_INVOKABLE void setAudioDevice(const QString &id);
    Q_INVOKABLE void cycleVideoDevice();
    Q_INVOKABLE void setVideoSink(QVideoSink *sink);

    Q_INVOKABLE void setMirrorPreview(bool mirror);
    Q_INVOKABLE void toggleMirrorPreview();

    Q_INVOKABLE void setMode(const QString &mode);
    Q_INVOKABLE void setTimerSeconds(int seconds);
    Q_INVOKABLE void cycleTimer();

    Q_INVOKABLE void setPhotosDir(const QString &dir);
    Q_INVOKABLE void setVideosDir(const QString &dir);

    Q_INVOKABLE void open();
    Q_INVOKABLE void startPreview();
    Q_INVOKABLE void close();
    Q_INVOKABLE void stopPreview();

    Q_INVOKABLE void capturePhoto();
    Q_INVOKABLE void cancelCountdown();

    Q_INVOKABLE void startRecording();
    Q_INVOKABLE void stopRecording();
    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void togglePauseRecording();
    Q_INVOKABLE void setMicEnabled(bool enabled);
    Q_INVOKABLE void toggleMic();

    Q_INVOKABLE void openLastCapture();
    Q_INVOKABLE void openPhotosFolder();
    Q_INVOKABLE void openVideosFolder();

    QString buildPhotoFilePath(const QDateTime &timestamp = QDateTime::currentDateTime()) const;
    QString buildVideoFilePath(const QDateTime &timestamp = QDateTime::currentDateTime()) const;

signals:
    void videoDevicesChanged();
    void audioDevicesChanged();
    void selectedVideoDeviceIdChanged();
    void selectedAudioDeviceIdChanged();
    void videoSinkChanged();
    void mirrorPreviewChanged();
    void activeChanged();
    void hasCameraChanged();
    void hasAudioInputChanged();
    void errorMessageChanged();
    void modeChanged();
    void timerSecondsChanged();
    void countdownRemainingChanged();
    void lastCapturePathChanged();
    void photosDirChanged();
    void videosDirChanged();
    void recordingChanged();
    void pausedChanged();
    void micEnabledChanged();
    void durationChanged();

    void photoCaptured(const QString &filePath);
    void shutterFlashRequested();
    void videoSaved(const QString &filePath);
    void errorOccurred(const QString &message);

private:
    void setError(const QString &message);
    void clearError();
    bool ensureSessionObjects();
    bool rebuildCameraForSelectedDevice();
    void rebuildAudioInputForSelectedDevice();
    void releaseAudioInput();
    void ensurePreviewRunning();
    void configureRecorderFormat();
    void stopCameraIfIdle();
    void performPhotoCapture();
    void handleCountdownTick();
    void updateActiveState(bool nextActive);
    bool ensureDirectory(const QString &dirPath);
    QString uniqueFilePath(const QString &dirPath,
                           const QString &prefix,
                           const QString &extension,
                           const QDateTime &timestamp) const;

    static CameraController *s_instance;

    QMediaDevices *m_mediaDevices = nullptr;
    QMediaCaptureSession *m_captureSession = nullptr;
    QCamera *m_camera = nullptr;
    QAudioInput *m_audioInput = nullptr;
    QImageCapture *m_imageCapture = nullptr;
    QMediaRecorder *m_recorder = nullptr;
    QPointer<QVideoSink> m_videoSink;

    QVariantList m_videoDevices;
    QVariantList m_audioDevices;
    QString m_selectedVideoDeviceId;
    QString m_selectedAudioDeviceId;

    bool m_mirrorPreview = true;
    bool m_previewOpen = false;
    bool m_active = false;
    bool m_hasCamera = false;
    bool m_hasAudioInput = false;
    QString m_errorMessage;

    QString m_mode = QStringLiteral("photo");
    int m_timerSeconds = 0;
    int m_countdownRemaining = 0;
    QTimer m_countdownTimer;

    QString m_lastCapturePath;
    QString m_photosDir;
    QString m_videosDir;
    QString m_currentVideoPath;

    bool m_recording = false;
    bool m_paused = false;
    bool m_micEnabled = true;
    qint64 m_durationMs = 0;
};
