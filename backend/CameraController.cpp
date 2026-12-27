#include "CameraController.h"
#include "../common/ScopedLaunch.h"

#include <QAudioDevice>
#include <QAudioInput>
#include <QCamera>
#include <QCameraDevice>
#include <QDir>
#include <QFileInfo>
#include <QImageCapture>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QMediaFormat>
#include <QMediaRecorder>
#include <QStandardPaths>
#include <QUrl>
#include <QVariantMap>
#include <QVideoSink>

CameraController *CameraController::s_instance = nullptr;

namespace {
int normalizeTimerSeconds(int seconds)
{
    if (seconds == 3 || seconds == 5)
        return seconds;
    return 0;
}

QString normalizeMode(const QString &mode)
{
    const QString cleaned = mode.trimmed().toLower();
    if (cleaned == QLatin1String("video"))
        return QStringLiteral("video");
    return QStringLiteral("photo");
}

QCameraDevice findVideoDevice(const QString &deviceId)
{
    const QList<QCameraDevice> devices = QMediaDevices::videoInputs();
    if (devices.isEmpty())
        return QCameraDevice();

    if (!deviceId.isEmpty()) {
        for (const QCameraDevice &device : devices) {
            if (QString::fromUtf8(device.id()) == deviceId)
                return device;
        }
    }

    const QCameraDevice fallback = QMediaDevices::defaultVideoInput();
    if (!fallback.isNull())
        return fallback;

    return devices.first();
}

QAudioDevice findAudioDevice(const QString &deviceId)
{
    const QList<QAudioDevice> devices = QMediaDevices::audioInputs();
    if (devices.isEmpty())
        return QAudioDevice();

    if (!deviceId.isEmpty()) {
        for (const QAudioDevice &device : devices) {
            if (QString::fromUtf8(device.id()) == deviceId)
                return device;
        }
    }

    const QAudioDevice fallback = QMediaDevices::defaultAudioInput();
    if (!fallback.isNull())
        return fallback;

    return devices.first();
}

QString defaultPicturesDir()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString root = base.isEmpty() ? (QDir::homePath() + QStringLiteral("/Pictures")) : base;
    return QDir(root).filePath(QStringLiteral("TideIsland"));
}

QString defaultVideosDir()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    const QString root = base.isEmpty() ? (QDir::homePath() + QStringLiteral("/Videos")) : base;
    return QDir(root).filePath(QStringLiteral("TideIsland"));
}

void openWithXdg(const QString &path)
{
    if (path.isEmpty())
        return;
    ScopedLaunch::startDetached({QStringLiteral("xdg-open"), path});
}
} // namespace

CameraController::CameraController(QObject *parent)
    : QObject(parent)
    , m_photosDir(defaultPicturesDir())
    , m_videosDir(defaultVideosDir())
{
    s_instance = this;

    m_countdownTimer.setInterval(1000);
    connect(&m_countdownTimer, &QTimer::timeout, this, &CameraController::handleCountdownTick);

    m_mediaDevices = new QMediaDevices(this);
    connect(m_mediaDevices, &QMediaDevices::videoInputsChanged, this, [this]() {
        const QString prevSelected = m_selectedVideoDeviceId;
        refreshDevices();

        if (!m_hasCamera) {
            if (m_recording && m_recorder)
                m_recorder->stop();
            if (m_camera) {
                m_camera->stop();
                if (m_captureSession)
                    m_captureSession->setCamera(nullptr);
                m_camera->deleteLater();
                m_camera = nullptr;
            }
            cancelCountdown();
            updateActiveState(false);
            if (m_previewOpen)
                setError(QStringLiteral("No camera detected"));
            return;
        }

        if (m_previewOpen && (!m_camera || prevSelected != m_selectedVideoDeviceId)) {
            if (rebuildCameraForSelectedDevice() && m_camera)
                m_camera->start();
        }
    });

    connect(m_mediaDevices, &QMediaDevices::audioInputsChanged, this, [this]() {
        refreshDevices();
        if (m_audioInput && !m_recording)
            rebuildAudioInputForSelectedDevice();
    });

    refreshDevices();
}

CameraController::~CameraController()
{
    m_countdownTimer.stop();

    if (m_recorder && m_recorder->recorderState() != QMediaRecorder::StoppedState)
        m_recorder->stop();

    if (m_camera)
        m_camera->stop();

    if (m_captureSession) {
        m_captureSession->setVideoSink(nullptr);
        m_captureSession->setAudioInput(nullptr);
        m_captureSession->setImageCapture(nullptr);
        m_captureSession->setRecorder(nullptr);
        m_captureSession->setCamera(nullptr);
    }

    if (s_instance == this)
        s_instance = nullptr;
}

CameraController *CameraController::instance()
{
    return s_instance;
}

QString CameraController::formatDuration(qint64 durationMs)
{
    const qint64 totalSeconds = qMax<qint64>(0, durationMs / 1000);
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;

    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }

    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString CameraController::buildMediaFileName(const QString &prefix,
                                             const QString &extension,
                                             const QDateTime &timestamp)
{
    const QDateTime ts = timestamp.isValid() ? timestamp : QDateTime::currentDateTime();
    const QString ext = extension.startsWith(QLatin1Char('.')) ? extension.mid(1) : extension;
    return QStringLiteral("%1_%2.%3")
        .arg(prefix, ts.toString(QStringLiteral("yyyyMMdd_HHmmss")), ext);
}

QVariantList CameraController::videoDevices() const { return m_videoDevices; }
QVariantList CameraController::audioDevices() const { return m_audioDevices; }
QString CameraController::selectedVideoDeviceId() const { return m_selectedVideoDeviceId; }
QString CameraController::selectedAudioDeviceId() const { return m_selectedAudioDeviceId; }
QVideoSink *CameraController::videoSink() const { return m_videoSink.data(); }
bool CameraController::mirrorPreview() const { return m_mirrorPreview; }
bool CameraController::active() const { return m_active; }
bool CameraController::hasCamera() const { return m_hasCamera; }
bool CameraController::hasAudioInput() const { return m_hasAudioInput; }
QString CameraController::errorMessage() const { return m_errorMessage; }
QString CameraController::mode() const { return m_mode; }
int CameraController::timerSeconds() const { return m_timerSeconds; }
int CameraController::countdownRemaining() const { return m_countdownRemaining; }
QString CameraController::lastCapturePath() const { return m_lastCapturePath; }
QString CameraController::photosDir() const { return m_photosDir; }
QString CameraController::videosDir() const { return m_videosDir; }
bool CameraController::recording() const { return m_recording; }
bool CameraController::paused() const { return m_paused; }
bool CameraController::micEnabled() const { return m_micEnabled; }
qint64 CameraController::durationMs() const { return m_durationMs; }
QString CameraController::durationFormatted() const { return formatDuration(m_durationMs); }

void CameraController::refreshDevices()
{
    const QList<QCameraDevice> cams = QMediaDevices::videoInputs();
    QVariantList nextVideoDevices;
    nextVideoDevices.reserve(cams.size());
    bool selectedCamValid = false;

    for (const QCameraDevice &cam : cams) {
        const QString id = QString::fromUtf8(cam.id());
        if (!m_selectedVideoDeviceId.isEmpty() && id == m_selectedVideoDeviceId)
            selectedCamValid = true;
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), id);
        entry.insert(QStringLiteral("description"), cam.description().isEmpty() ? QStringLiteral("Camera") : cam.description());
        entry.insert(QStringLiteral("isDefault"), cam.isDefault());
        nextVideoDevices.append(entry);
    }

    const bool nextHasCamera = !cams.isEmpty();
    QString nextSelectedCam = m_selectedVideoDeviceId;
    if (!nextHasCamera) {
        nextSelectedCam.clear();
    } else if (!selectedCamValid) {
        const QCameraDevice def = QMediaDevices::defaultVideoInput();
        nextSelectedCam = QString::fromUtf8((def.isNull() ? cams.first() : def).id());
    }

    if (m_videoDevices != nextVideoDevices) {
        m_videoDevices = nextVideoDevices;
        emit videoDevicesChanged();
    }
    if (m_hasCamera != nextHasCamera) {
        m_hasCamera = nextHasCamera;
        emit hasCameraChanged();
    }
    if (m_selectedVideoDeviceId != nextSelectedCam) {
        m_selectedVideoDeviceId = nextSelectedCam;
        emit selectedVideoDeviceIdChanged();
    }

    const QList<QAudioDevice> mics = QMediaDevices::audioInputs();
    QVariantList nextAudioDevices;
    nextAudioDevices.reserve(mics.size());
    bool selectedMicValid = false;

    for (const QAudioDevice &mic : mics) {
        const QString id = QString::fromUtf8(mic.id());
        if (!m_selectedAudioDeviceId.isEmpty() && id == m_selectedAudioDeviceId)
            selectedMicValid = true;
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), id);
        entry.insert(QStringLiteral("description"), mic.description().isEmpty() ? QStringLiteral("Microphone") : mic.description());
        entry.insert(QStringLiteral("isDefault"), mic.isDefault());
        nextAudioDevices.append(entry);
    }

    const bool nextHasAudio = !mics.isEmpty();
    QString nextSelectedMic = m_selectedAudioDeviceId;
    if (!nextHasAudio) {
        nextSelectedMic.clear();
    } else if (!selectedMicValid) {
        const QAudioDevice def = QMediaDevices::defaultAudioInput();
        nextSelectedMic = QString::fromUtf8((def.isNull() ? mics.first() : def).id());
    }

    if (m_audioDevices != nextAudioDevices) {
        m_audioDevices = nextAudioDevices;
        emit audioDevicesChanged();
    }
    if (m_hasAudioInput != nextHasAudio) {
        m_hasAudioInput = nextHasAudio;
        emit hasAudioInputChanged();
    }
    if (m_selectedAudioDeviceId != nextSelectedMic) {
        m_selectedAudioDeviceId = nextSelectedMic;
        emit selectedAudioDeviceIdChanged();
    }
}

void CameraController::setVideoDevice(const QString &id)
{
    if (m_recording) {
        setError(QStringLiteral("Cannot switch camera while recording"));
        return;
    }

    const QString cleaned = id.trimmed();
    if (cleaned.isEmpty() || cleaned == m_selectedVideoDeviceId)
        return;

    bool found = false;
    for (const QVariant &entry : m_videoDevices) {
        if (entry.toMap().value(QStringLiteral("id")).toString() == cleaned) {
            found = true;
            break;
        }
    }
    if (!found)
        return;

    m_selectedVideoDeviceId = cleaned;
    emit selectedVideoDeviceIdChanged();
    clearError();

    if (m_previewOpen) {
        if (rebuildCameraForSelectedDevice() && m_camera)
            m_camera->start();
    }
}

void CameraController::setAudioDevice(const QString &id)
{
    const QString cleaned = id.trimmed();
    if (cleaned.isEmpty() || cleaned == m_selectedAudioDeviceId)
        return;

    bool found = false;
    for (const QVariant &entry : m_audioDevices) {
        if (entry.toMap().value(QStringLiteral("id")).toString() == cleaned) {
            found = true;
            break;
        }
    }
    if (!found)
        return;

    m_selectedAudioDeviceId = cleaned;
    emit selectedAudioDeviceIdChanged();

    if (m_audioInput && !m_recording)
        rebuildAudioInputForSelectedDevice();
}

void CameraController::cycleVideoDevice()
{
    if (m_videoDevices.size() < 2 || m_recording)
        return;

    int currentIdx = 0;
    for (int i = 0; i < m_videoDevices.size(); ++i) {
        if (m_videoDevices.at(i).toMap().value(QStringLiteral("id")).toString() == m_selectedVideoDeviceId) {
            currentIdx = i;
            break;
        }
    }

    const int nextIdx = (currentIdx + 1) % m_videoDevices.size();
    setVideoDevice(m_videoDevices.at(nextIdx).toMap().value(QStringLiteral("id")).toString());
}

void CameraController::setVideoSink(QVideoSink *sink)
{
    if (m_videoSink.data() == sink)
        return;

    m_videoSink = sink;
    if (m_captureSession)
        m_captureSession->setVideoSink(sink);
    emit videoSinkChanged();
}

void CameraController::setMirrorPreview(bool mirror)
{
    if (m_mirrorPreview == mirror)
        return;
    m_mirrorPreview = mirror;
    emit mirrorPreviewChanged();
}

void CameraController::toggleMirrorPreview()
{
    setMirrorPreview(!m_mirrorPreview);
}

void CameraController::setMode(const QString &mode)
{
    const QString next = normalizeMode(mode);
    if (m_mode == next)
        return;

    if (m_recording && next == QLatin1String("photo"))
        return;

    cancelCountdown();
    m_mode = next;
    emit modeChanged();
}

void CameraController::setTimerSeconds(int seconds)
{
    const int normalized = normalizeTimerSeconds(seconds);
    if (m_timerSeconds == normalized)
        return;

    cancelCountdown();
    m_timerSeconds = normalized;
    emit timerSecondsChanged();
}

void CameraController::cycleTimer()
{
    if (m_timerSeconds == 0)
        setTimerSeconds(3);
    else if (m_timerSeconds == 3)
        setTimerSeconds(5);
    else
        setTimerSeconds(0);
}

void CameraController::setPhotosDir(const QString &dir)
{
    const QString cleaned = dir.trimmed();
    if (cleaned.isEmpty() || m_photosDir == cleaned)
        return;
    m_photosDir = cleaned;
    emit photosDirChanged();
}

void CameraController::setVideosDir(const QString &dir)
{
    const QString cleaned = dir.trimmed();
    if (cleaned.isEmpty() || m_videosDir == cleaned)
        return;
    m_videosDir = cleaned;
    emit videosDirChanged();
}

void CameraController::open()
{
    startPreview();
}

void CameraController::startPreview()
{
    m_previewOpen = true;
    refreshDevices();

    if (!m_hasCamera) {
        updateActiveState(false);
        setError(QStringLiteral("No camera detected"));
        return;
    }

    if (!ensureSessionObjects()) {
        updateActiveState(false);
        return;
    }

    if (!m_camera && !rebuildCameraForSelectedDevice()) {
        updateActiveState(false);
        return;
    }

    if (m_captureSession && m_videoSink)
        m_captureSession->setVideoSink(m_videoSink.data());

    clearError();
    if (m_camera && !m_camera->isActive())
        m_camera->start();
    updateActiveState(m_camera && m_camera->isActive());
}

void CameraController::close()
{
    stopPreview();
}

void CameraController::stopPreview()
{
    cancelCountdown();
    m_previewOpen = false;
    stopCameraIfIdle();
}

void CameraController::capturePhoto()
{
    if (m_countdownRemaining > 0) {
        cancelCountdown();
        return;
    }

    refreshDevices();
    if (!m_hasCamera) {
        setError(QStringLiteral("No camera detected"));
        return;
    }

    if (m_timerSeconds > 0) {
        m_countdownRemaining = m_timerSeconds;
        emit countdownRemainingChanged();
        m_countdownTimer.start();
        return;
    }

    performPhotoCapture();
}

void CameraController::cancelCountdown()
{
    m_countdownTimer.stop();
    if (m_countdownRemaining != 0) {
        m_countdownRemaining = 0;
        emit countdownRemainingChanged();
    }
}

void CameraController::startRecording()
{
    if (m_recording)
        return;

    cancelCountdown();
    refreshDevices();
    if (!m_hasCamera) {
        setError(QStringLiteral("No camera detected"));
        return;
    }

    if (!ensureSessionObjects())
        return;

    if (!m_camera && !rebuildCameraForSelectedDevice())
        return;

    if (!ensureDirectory(m_videosDir)) {
        setError(QStringLiteral("Failed to create videos directory: %1").arg(m_videosDir));
        return;
    }

    if (m_hasAudioInput)
        rebuildAudioInputForSelectedDevice();

    configureRecorderFormat();

    m_currentVideoPath = buildVideoFilePath();
    m_recorder->setOutputLocation(QUrl::fromLocalFile(m_currentVideoPath));

    clearError();
    if (m_camera && !m_camera->isActive())
        m_camera->start();

    m_recorder->record();
}

void CameraController::stopRecording()
{
    if (!m_recorder)
        return;

    if (m_recorder->recorderState() != QMediaRecorder::StoppedState)
        m_recorder->stop();
}

void CameraController::toggleRecording()
{
    if (m_recording)
        stopRecording();
    else
        startRecording();
}

void CameraController::togglePauseRecording()
{
    if (!m_recorder || !m_recording)
        return;

    if (m_recorder->recorderState() == QMediaRecorder::PausedState)
        m_recorder->record();
    else if (m_recorder->recorderState() == QMediaRecorder::RecordingState)
        m_recorder->pause();
}

void CameraController::setMicEnabled(bool enabled)
{
    if (m_micEnabled == enabled)
        return;
    m_micEnabled = enabled;
    if (m_audioInput)
        m_audioInput->setMuted(!m_micEnabled);
    emit micEnabledChanged();
}

void CameraController::toggleMic()
{
    setMicEnabled(!m_micEnabled);
}

void CameraController::openLastCapture()
{
    openWithXdg(m_lastCapturePath);
}

void CameraController::openPhotosFolder()
{
    ensureDirectory(m_photosDir);
    openWithXdg(m_photosDir);
}

void CameraController::openVideosFolder()
{
    ensureDirectory(m_videosDir);
    openWithXdg(m_videosDir);
}

QString CameraController::buildPhotoFilePath(const QDateTime &timestamp) const
{
    return uniqueFilePath(m_photosDir, QStringLiteral("IMG"), QStringLiteral("jpg"), timestamp);
}

QString CameraController::buildVideoFilePath(const QDateTime &timestamp) const
{
    return uniqueFilePath(m_videosDir, QStringLiteral("VID"), QStringLiteral("mp4"), timestamp);
}

void CameraController::setError(const QString &message)
{
    if (m_errorMessage != message) {
        m_errorMessage = message;
        emit errorMessageChanged();
    }
    if (!message.isEmpty())
        emit errorOccurred(message);
}

void CameraController::clearError()
{
    if (!m_errorMessage.isEmpty()) {
        m_errorMessage.clear();
        emit errorMessageChanged();
    }
}

bool CameraController::ensureSessionObjects()
{
    if (!m_captureSession)
        m_captureSession = new QMediaCaptureSession(this);

    if (m_videoSink)
        m_captureSession->setVideoSink(m_videoSink.data());

    if (!m_imageCapture) {
        m_imageCapture = new QImageCapture(this);
        m_imageCapture->setFileFormat(QImageCapture::JPEG);
        m_imageCapture->setQuality(QImageCapture::HighQuality);
        m_captureSession->setImageCapture(m_imageCapture);

        connect(m_imageCapture, &QImageCapture::imageSaved, this, [this](int, const QString &fileName) {
            if (!fileName.isEmpty()) {
                m_lastCapturePath = fileName;
                emit lastCapturePathChanged();
                clearError();
                emit photoCaptured(fileName);
            }
        });

        connect(m_imageCapture, &QImageCapture::errorOccurred, this,
                [this](int, QImageCapture::Error, const QString &errorString) {
                    setError(errorString.isEmpty() ? QStringLiteral("Failed to capture photo") : errorString);
                });
    }

    if (!m_recorder) {
        m_recorder = new QMediaRecorder(this);
        m_captureSession->setRecorder(m_recorder);

        connect(m_recorder, &QMediaRecorder::actualLocationChanged, this, [this](const QUrl &location) {
            const QString localPath = location.toLocalFile();
            if (!localPath.isEmpty())
                m_currentVideoPath = localPath;
        });

        connect(m_recorder, &QMediaRecorder::durationChanged, this, [this](qint64 duration) {
            if (m_durationMs != duration) {
                m_durationMs = duration;
                emit durationChanged();
            }
        });

        connect(m_recorder, &QMediaRecorder::recorderStateChanged, this,
                [this](QMediaRecorder::RecorderState state) {
                    const bool wasRecording = m_recording;
                    const bool nextRecording = (state != QMediaRecorder::StoppedState);
                    const bool nextPaused = (state == QMediaRecorder::PausedState);

                    if (m_recording != nextRecording) {
                        m_recording = nextRecording;
                        emit recordingChanged();
                    }
                    if (m_paused != nextPaused) {
                        m_paused = nextPaused;
                        emit pausedChanged();
                    }

                    if (state == QMediaRecorder::PausedState && m_previewOpen) {
                        ensurePreviewRunning();
                    } else if (state == QMediaRecorder::StoppedState && wasRecording) {
                        const QString savedPath = m_currentVideoPath;
                        m_currentVideoPath.clear();
                        if (m_durationMs != 0) {
                            m_durationMs = 0;
                            emit durationChanged();
                        }
                        releaseAudioInput();
                        if (!savedPath.isEmpty() && QFileInfo::exists(savedPath)) {
                            m_lastCapturePath = savedPath;
                            emit lastCapturePathChanged();
                            emit videoSaved(savedPath);
                        }
                        if (m_previewOpen)
                            ensurePreviewRunning();
                        else
                            stopCameraIfIdle();
                    }
                });

        connect(m_recorder, &QMediaRecorder::errorOccurred, this,
                [this](QMediaRecorder::Error, const QString &errorString) {
                    setError(errorString.isEmpty() ? QStringLiteral("Video recording error") : errorString);
                });
    }

    return true;
}

bool CameraController::rebuildCameraForSelectedDevice()
{
    if (!ensureSessionObjects())
        return false;

    const QCameraDevice device = findVideoDevice(m_selectedVideoDeviceId);
    if (device.isNull()) {
        setError(QStringLiteral("No camera detected"));
        return false;
    }

    if (m_camera) {
        m_camera->stop();
        m_captureSession->setCamera(nullptr);
        m_camera->deleteLater();
        m_camera = nullptr;
    }

    m_camera = new QCamera(device, this);
    connect(m_camera, &QCamera::activeChanged, this, [this](bool isActive) {
        updateActiveState(isActive);
    });
    connect(m_camera, &QCamera::errorOccurred, this,
            [this](QCamera::Error, const QString &errorString) {
                setError(errorString.isEmpty() ? QStringLiteral("Camera error") : errorString);
            });

    m_captureSession->setCamera(m_camera);
    return true;
}

void CameraController::rebuildAudioInputForSelectedDevice()
{
    if (!m_captureSession)
        return;

    const QAudioDevice device = findAudioDevice(m_selectedAudioDeviceId);
    if (device.isNull()) {
        releaseAudioInput();
        return;
    }

    if (!m_audioInput) {
        m_audioInput = new QAudioInput(device, this);
        m_captureSession->setAudioInput(m_audioInput);
    } else if (m_audioInput->device().id() != device.id()) {
        m_audioInput->setDevice(device);
    }

    m_audioInput->setMuted(!m_micEnabled);
}

void CameraController::releaseAudioInput()
{
    if (!m_audioInput)
        return;

    if (m_captureSession)
        m_captureSession->setAudioInput(nullptr);
    m_audioInput->deleteLater();
    m_audioInput = nullptr;
}

void CameraController::ensurePreviewRunning()
{
    if (!m_previewOpen || !m_hasCamera)
        return;

    if (!ensureSessionObjects())
        return;

    if (m_captureSession && m_videoSink)
        m_captureSession->setVideoSink(m_videoSink.data());

    if (!m_camera && !rebuildCameraForSelectedDevice())
        return;

    if (m_camera && !m_camera->isActive())
        m_camera->start();
    updateActiveState(m_camera && m_camera->isActive());
}

void CameraController::configureRecorderFormat()
{
    if (!m_recorder)
        return;

    QMediaFormat format(QMediaFormat::MPEG4);

    // Pick best supported video codec for MP4 container
    format.setVideoCodec(QMediaFormat::VideoCodec::H264);
    if (!format.isSupported(QMediaFormat::Encode)) {
        format.setVideoCodec(QMediaFormat::VideoCodec::VP9);
        if (!format.isSupported(QMediaFormat::Encode))
            format.setVideoCodec(QMediaFormat::VideoCodec::Unspecified);
    }

    // Pick best supported audio codec for MP4 container
    format.setAudioCodec(QMediaFormat::AudioCodec::AAC);
    if (!format.isSupported(QMediaFormat::Encode)) {
        format.setAudioCodec(QMediaFormat::AudioCodec::Opus);
        if (!format.isSupported(QMediaFormat::Encode))
            format.setAudioCodec(QMediaFormat::AudioCodec::Unspecified);
    }

    if (!format.isSupported(QMediaFormat::Encode)) {
        format.setFileFormat(QMediaFormat::UnspecifiedFormat);
        format.setVideoCodec(QMediaFormat::VideoCodec::Unspecified);
        format.setAudioCodec(QMediaFormat::AudioCodec::Unspecified);
    }

    m_recorder->setMediaFormat(format);
    m_recorder->setQuality(QMediaRecorder::HighQuality);
}

void CameraController::stopCameraIfIdle()
{
    if (m_recording || m_previewOpen)
        return;

    releaseAudioInput();
    if (m_camera) {
        m_camera->stop();
        if (m_captureSession)
            m_captureSession->setCamera(nullptr);
        m_camera->deleteLater();
        m_camera = nullptr;
    }
    updateActiveState(false);
}

void CameraController::performPhotoCapture()
{
    if (!ensureSessionObjects())
        return;

    if (!m_camera && !rebuildCameraForSelectedDevice())
        return;

    if (!ensureDirectory(m_photosDir)) {
        setError(QStringLiteral("Failed to create photos directory: %1").arg(m_photosDir));
        return;
    }

    if (m_camera && !m_camera->isActive())
        m_camera->start();

    if (!m_imageCapture->isReadyForCapture()) {
        setError(QStringLiteral("Camera is still initializing, please try again"));
        return;
    }

    const QString targetPath = buildPhotoFilePath();
    emit shutterFlashRequested();
    m_imageCapture->captureToFile(targetPath);
}

void CameraController::handleCountdownTick()
{
    if (m_countdownRemaining <= 1) {
        cancelCountdown();
        performPhotoCapture();
        return;
    }

    m_countdownRemaining -= 1;
    emit countdownRemainingChanged();
}

void CameraController::updateActiveState(bool nextActive)
{
    if (m_active == nextActive)
        return;
    m_active = nextActive;
    emit activeChanged();
}

bool CameraController::ensureDirectory(const QString &dirPath)
{
    if (dirPath.isEmpty())
        return false;
    return QDir().mkpath(dirPath);
}

QString CameraController::uniqueFilePath(const QString &dirPath,
                                         const QString &prefix,
                                         const QString &extension,
                                         const QDateTime &timestamp) const
{
    const QDir dir(dirPath);
    const QString baseName = buildMediaFileName(prefix, extension, timestamp);
    QString candidate = dir.filePath(baseName);
    if (!QFileInfo::exists(candidate))
        return candidate;

    const QFileInfo info(baseName);
    const QString stem = info.completeBaseName();
    const QString ext = info.suffix();
    for (int i = 1; i < 1000; ++i) {
        candidate = dir.filePath(QStringLiteral("%1_%2.%3").arg(stem).arg(i).arg(ext));
        if (!QFileInfo::exists(candidate))
            return candidate;
    }
    return candidate;
}
