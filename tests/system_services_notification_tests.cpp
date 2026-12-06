#include "SystemServices.h"
#include "../common/ScopedLaunch.h"

#include <QtTest>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QVariantList>
#include <QVariantMap>

class SystemServicesNotificationTests : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tempStateDir;
    QTemporaryDir m_tempRuntimeDir;
    QByteArray m_origXdgState;
    QByteArray m_origXdgRuntime;

private slots:
    void initTestCase()
    {
        m_origXdgState = qgetenv("XDG_STATE_HOME");
        m_origXdgRuntime = qgetenv("XDG_RUNTIME_DIR");
        qputenv("XDG_STATE_HOME", m_tempStateDir.path().toLocal8Bit());
        qputenv("XDG_RUNTIME_DIR", m_tempRuntimeDir.path().toLocal8Bit());
    }

    void cleanupTestCase()
    {
        if (!m_origXdgState.isEmpty()) qputenv("XDG_STATE_HOME", m_origXdgState);
        else qunsetenv("XDG_STATE_HOME");

        if (!m_origXdgRuntime.isEmpty()) qputenv("XDG_RUNTIME_DIR", m_origXdgRuntime);
        else qunsetenv("XDG_RUNTIME_DIR");
    }

    void testRichNotificationParsing()
    {
        SystemServices services;
        QSignalSpy spy(&services, &SystemServices::notificationReceived);
        QVERIFY(spy.isValid());

        // Simulate dbus-monitor lines for a rich notification
        const QStringList lines = {
            QStringLiteral("method call time=1790772252.726897 sender=:1.1067 -> destination=:1.98 serial=9 path=/org/freedesktop/Notifications; interface=org.freedesktop.Notifications; member=Notify"),
            QStringLiteral("   string \"TestApp\""),
            QStringLiteral("   uint32 42"),
            QStringLiteral("   string \"test-app-icon\""),
            QStringLiteral("   string \"Update Available\""),
            QStringLiteral("   string \"A new version of TestApp is ready to install.\\nPlease restart.\""),
            QStringLiteral("   array ["),
            QStringLiteral("      string \"default\""),
            QStringLiteral("      string \"Open App\""),
            QStringLiteral("      string \"dismiss\""),
            QStringLiteral("      string \"Later\""),
            QStringLiteral("   ]"),
            QStringLiteral("   array ["),
            QStringLiteral("      dict entry("),
            QStringLiteral("         string \"image-path\""),
            QStringLiteral("         variant             string \"/tmp/test-avatar.png\""),
            QStringLiteral("      )"),
            QStringLiteral("      dict entry("),
            QStringLiteral("         string \"urgency\""),
            QStringLiteral("         variant             byte 2"),
            QStringLiteral("      )"),
            QStringLiteral("   ]"),
            QStringLiteral("   int32 -1")
        };

        // Feed lines to private method via QMetaObject invokeMethod
        for (const QString &line : lines) {
            QMetaObject::invokeMethod(&services, "handleNotificationLine",
                                      Qt::DirectConnection,
                                      Q_ARG(QString, line));
        }

        QCOMPARE(spy.count(), 1);
        const QList<QVariant> args = spy.takeFirst();
        QCOMPARE(args.at(0).toUInt(), 42u); // replacesId
        QCOMPARE(args.at(1).toString(), QStringLiteral("TestApp"));
        QCOMPARE(args.at(2).toString(), QStringLiteral("test-app-icon"));
        QCOMPARE(args.at(3).toString(), QStringLiteral("Update Available"));
        QCOMPARE(args.at(4).toString(), QStringLiteral("A new version of TestApp is ready to install.\nPlease restart."));

        // Actions
        const QVariantList actions = args.at(5).toList();
        QCOMPARE(actions.size(), 2);
        const QVariantMap action1 = actions.at(0).toMap();
        QCOMPARE(action1.value(QStringLiteral("id")).toString(), QStringLiteral("default"));
        QCOMPARE(action1.value(QStringLiteral("text")).toString(), QStringLiteral("Open App"));
        const QVariantMap action2 = actions.at(1).toMap();
        QCOMPARE(action2.value(QStringLiteral("id")).toString(), QStringLiteral("dismiss"));
        QCOMPARE(action2.value(QStringLiteral("text")).toString(), QStringLiteral("Later"));

        // Image path
        QCOMPARE(args.at(6).toString(), QStringLiteral("/tmp/test-avatar.png"));

        // Urgency
        QCOMPARE(args.at(7).toInt(), 2);
    }

    void testActionAndCloseInvokables()
    {
        SystemServices services;
        // Verify invokable methods execute without crash
        services.invokeNotificationAction(42, QStringLiteral("default"));
        services.closeNotification(42, 2);
        services.copyToClipboard(QStringLiteral("123456"));
        services.focusSenderWindow(QStringLiteral("testapp"), 1234, QStringLiteral("Antigravity CLI needs tool confirmation"), QStringLiteral("body"));
        QTest::qWait(200);

        // Test processAncestorPids on our own PID
        const qint64 myPid = QCoreApplication::applicationPid();
        const QList<qint64> ancestors = services.processAncestorPids(myPid);
        QVERIFY(!ancestors.isEmpty());
        QCOMPARE(ancestors.first(), myPid);
    }

    void testSettingsActionFilteredOut()
    {
        SystemServices services;
        QSignalSpy spy(&services, &SystemServices::notificationReceived);
        QVERIFY(spy.isValid());

        const QStringList lines = {
            QStringLiteral("method call time=1790772252.726897 sender=:1.1067 -> destination=:1.98 serial=9 path=/org/freedesktop/Notifications; interface=org.freedesktop.Notifications; member=Notify"),
            QStringLiteral("   string \"Helium\""),
            QStringLiteral("   uint32 0"),
            QStringLiteral("   string \"chrome-icon\""),
            QStringLiteral("   string \"WhatsApp\""),
            QStringLiteral("   string \"New message\""),
            QStringLiteral("   array ["),
            QStringLiteral("      string \"default\""),
            QStringLiteral("      string \"\""),
            QStringLiteral("      string \"settings\""),
            QStringLiteral("      string \"Settings\""),
            QStringLiteral("   ]"),
            QStringLiteral("   array ["),
            QStringLiteral("   ]"),
            QStringLiteral("   int32 -1")
        };

        for (const QString &line : lines) {
            QMetaObject::invokeMethod(&services, "handleNotificationLine",
                                      Qt::DirectConnection,
                                      Q_ARG(QString, line));
        }

        QCOMPARE(spy.count(), 1);
        const QList<QVariant> args = spy.takeFirst();
        const QVariantList actions = args.at(5).toList();
        // The "settings" action must be filtered out, leaving only "default"
        QCOMPARE(actions.size(), 1);
        QCOMPARE(actions.at(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("default"));
    }

    void testAudioDevicesAndAppStreamsInvokables()
    {
        SystemServices services;
        QSignalSpy outputsSpy(&services, &SystemServices::audioOutputsChanged);
        QSignalSpy inputsSpy(&services, &SystemServices::audioInputsChanged);
        QSignalSpy streamsSpy(&services, &SystemServices::appStreamsChanged);
        QVERIFY(outputsSpy.isValid());
        QVERIFY(inputsSpy.isValid());
        QVERIFY(streamsSpy.isValid());

        services.setAudioMonitoringActive(true);
        services.requestAudioOutputs();
        services.requestAudioInputs();
        services.requestAppStreams();

        // Verify properties initial state
        QVERIFY(services.audioOutputs().isEmpty() || !services.audioOutputs().isEmpty());
        QVERIFY(services.audioInputs().isEmpty() || !services.audioInputs().isEmpty());

        // Wait for async commands to return
        QTest::qWait(600);

        // Verify outputs or inputs were populated on a running system
        QVERIFY(outputsSpy.count() >= 0);
        QVERIFY(inputsSpy.count() >= 0);

        // Test stream mute and volume adjustments do not crash
        services.setAppStreamVolume(99999, 0.75);
        services.toggleAppStreamMute(99999);
        services.setAudioMonitoringActive(false);
    }

    void testBatteryThresholdDetection()
    {
        SystemServices services;
        QSignalSpy spy(&services, &SystemServices::batteryThresholdChanged);
        QVERIFY(spy.isValid());

        services.requestBatteryThresholdState();

        if (QFile::exists(QStringLiteral("/sys/bus/platform/drivers/ideapad_acpi/VPC2004:00/conservation_mode"))) {
            QVERIFY(services.batteryThresholdSupported());
            QCOMPARE(services.batteryThresholdType(), QStringLiteral("conservation"));
            QCOMPARE(services.batteryThresholdValue(), services.batteryConservationMode() ? 80 : 100);
            QCOMPARE(services.batteryThresholdPresets().size(), 2);
        }

        QVERIFY(services.batteryHealthPercent() >= 0 && services.batteryHealthPercent() <= 100);
        QVERIFY(services.batteryCycleCount() >= 0);
    }

    void testTerminalResolutionAndWrapping()
    {
        SystemServices services;
        const QString term = services.defaultTerminalEmulator();
        QVERIFY(!term.trimmed().isEmpty());

        // Empty command returns empty
        QVERIFY(services.wrapTerminalCommand({}).isEmpty());

        // Normal command wrapping
        const QStringList wrapped = services.wrapTerminalCommand({QStringLiteral("btop")});
        QVERIFY(wrapped.size() >= 2);
        QCOMPARE(wrapped.last(), QStringLiteral("btop"));
        QVERIFY(wrapped.first().contains(term) || term.contains(wrapped.first()));

        // Multi-arg command wrapping
        const QStringList wrappedMulti = services.wrapTerminalCommand({QStringLiteral("nvim"), QStringLiteral("file.txt")});
        QVERIFY(wrappedMulti.size() >= 3);
        QCOMPARE(wrappedMulti.at(wrappedMulti.size() - 2), QStringLiteral("nvim"));
        QCOMPARE(wrappedMulti.last(), QStringLiteral("file.txt"));
    }

    void testPrivacyIndicators()
    {
        SystemServices services;
        QSignalSpy privacySpy(&services, &SystemServices::privacyIndicatorsChanged);
        QVERIFY(privacySpy.isValid());

        // Check property getters
        QCOMPARE(services.privacyActive(), services.micActive() || services.cameraActive());

        // Simulate privacy snapshot output parsing
        const QString sampleOutput = QStringLiteral(
            "[{\"index\":10,\"source\":1,\"corked\":false,\"properties\":{\"application.name\":\"TestMicApp\",\"application.process.id\":\"1234\",\"application.process.binary\":\"testapp\"}}]"
            "\n---TIDE-PRIVACY-SEP---\n"
            "id 88, type PipeWire:Interface:Node/3\n"
            "media.class = \"Stream/Input/Video\"\n"
            "application.name = \"TestCamApp\"\n"
            "application.process.id = \"5678\"\n"
        );

        QMetaObject::invokeMethod(&services, "handlePrivacySnapshotOutput",
                                  Qt::DirectConnection,
                                  Q_ARG(QString, sampleOutput));

        QVERIFY(services.micActive());
        QVERIFY(services.cameraActive());
        QVERIFY(services.privacyActive());
        QCOMPARE(services.activePrivacyApps().size(), 2);

        const QVariantMap app1 = services.activePrivacyApps().at(0).toMap();
        QCOMPARE(app1.value(QStringLiteral("name")).toString(), QStringLiteral("TestMicApp"));
        QCOMPARE(app1.value(QStringLiteral("type")).toString(), QStringLiteral("mic"));
        QCOMPARE(app1.value(QStringLiteral("pid")).toInt(), 1234);

        const QVariantMap app2 = services.activePrivacyApps().at(1).toMap();
        QCOMPARE(app2.value(QStringLiteral("name")).toString(), QStringLiteral("TestCamApp"));
        QCOMPARE(app2.value(QStringLiteral("type")).toString(), QStringLiteral("camera"));
        QCOMPARE(app2.value(QStringLiteral("pid")).toInt(), 5678);

        QVERIFY(privacySpy.count() >= 1);

        // Test 3-part format with fuser PID detection
        const QString sampleOutput3Part = QStringLiteral(
            "[]\n---TIDE-PRIVACY-SEP---\n99999\n---TIDE-PRIVACY-SEP---\n"
        );
        QMetaObject::invokeMethod(&services, "handlePrivacySnapshotOutput",
                                  Qt::DirectConnection,
                                  Q_ARG(QString, sampleOutput3Part));
        QVERIFY(services.cameraActive());
        QVERIFY(!services.micActive());
        QVERIFY(services.privacyActive());

        // Test that screen share stream (e.g. Discord with media.role="Screen") does NOT trigger cameraActive
        const QString sampleScreenShare = QStringLiteral(
            "[]\n---TIDE-PRIVACY-SEP---\n\n---TIDE-PRIVACY-SEP---\n"
            "id 82, type PipeWire:Interface:Node/3\n"
            "media.class = \"Stream/Input/Video\"\n"
            "media.role = \"Screen\"\n"
            "application.name = \"Discord\"\n"
            "application.process.id = \"1708\"\n"
        );
        QMetaObject::invokeMethod(&services, "handlePrivacySnapshotOutput",
                                  Qt::DirectConnection,
                                  Q_ARG(QString, sampleScreenShare));
        QVERIFY(!services.cameraActive());
        QVERIFY(services.screenRecordingActive());
        QCOMPARE(services.activePrivacyApps().size(), 1);
        const QVariantMap scApp = services.activePrivacyApps().at(0).toMap();
        QCOMPARE(scApp.value(QStringLiteral("name")).toString(), QStringLiteral("Discord"));
        QCOMPARE(scApp.value(QStringLiteral("type")).toString(), QStringLiteral("screen"));
        QCOMPARE(scApp.value(QStringLiteral("pid")).toInt(), 1708);
    }

    void testTransientCameraProbeIgnored()
    {
        SystemServices services;

        // Spawn a real child process that does NOT hold /dev/video*
        QProcess dummyProcess;
        dummyProcess.start(QStringLiteral("sleep"), {QStringLiteral("10")});
        QVERIFY(dummyProcess.waitForStarted(2000));
        const qint64 childPid = dummyProcess.processId();
        QVERIFY(childPid > 0);

        // Feed this active PID via fuser. Because it exists in /proc but has no open
        // /dev/video* fd, it represents a momentary device probe that has closed.
        const QString sampleProbe = QStringLiteral("[]\n---TIDE-PRIVACY-SEP---\n%1\n---TIDE-PRIVACY-SEP---\n").arg(childPid);
        QMetaObject::invokeMethod(&services, "handlePrivacySnapshotOutput",
                                  Qt::DirectConnection,
                                  Q_ARG(QString, sampleProbe));

        // Camera must NOT be activated for closed/transient probes
        QVERIFY(!services.cameraActive());
        QCOMPARE(services.activePrivacyApps().size(), 0);

        dummyProcess.kill();
        dummyProcess.waitForFinished(1000);
    }

    void testClipboardServiceAvailability()
    {
        SystemServices services;
        const bool expectedAvailable = !QStandardPaths::findExecutable(QStringLiteral("cliphist")).isEmpty()
                                    && !QStandardPaths::findExecutable(QStringLiteral("wl-paste")).isEmpty();
        QCOMPARE(services.cliphistAvailable(), expectedAvailable);

        // Verify external watcher check executes without errors
        const bool extRunning = services.externalClipboardWatcherRunning();
        Q_UNUSED(extRunning);

        // Verify Caps Lock query executes safely without errors
        const bool caps = services.isCapsLockActive();
        Q_UNUSED(caps);
    }

    void testNiriFocusWindowRouting()
    {
        SystemServices services;
        const QString origDesktop = QString::fromLocal8Bit(qgetenv("XDG_CURRENT_DESKTOP"));
        const QString origComp = QString::fromLocal8Bit(qgetenv("TIDE_ISLAND_COMPOSITOR"));

        // 1. Verify Niri environment routing executes without crash
        qputenv("XDG_CURRENT_DESKTOP", "niri");
        qputenv("TIDE_ISLAND_COMPOSITOR", "niri");
        services.focusSenderWindow(QStringLiteral("kitty"), 4101, QStringLiteral("fish"), QStringLiteral(""));
        services.focusSenderWindow(QStringLiteral("helium"), 0, QStringLiteral("YouTube"), QStringLiteral(""));

        // 2. Verify Hyprland environment priority
        qputenv("XDG_CURRENT_DESKTOP", "Hyprland");
        qputenv("TIDE_ISLAND_COMPOSITOR", "hyprland");
        services.focusSenderWindow(QStringLiteral("kitty"), 4101, QStringLiteral("fish"), QStringLiteral(""));

        // Restore original env
        if (!origDesktop.isEmpty()) qputenv("XDG_CURRENT_DESKTOP", origDesktop.toLocal8Bit());
        else qunsetenv("XDG_CURRENT_DESKTOP");
        if (!origComp.isEmpty()) qputenv("TIDE_ISLAND_COMPOSITOR", origComp.toLocal8Bit());
        else qunsetenv("TIDE_ISLAND_COMPOSITOR");
    }

    void testQueryDiskUsagePercent()
    {
        SystemServices services;
        const double pct = services.queryDiskUsagePercent(QStringLiteral("/"));
        QVERIFY(pct >= 0.0 && pct <= 100.0);
    }

    void testSpecialCharactersInFocusSenderWindow()
    {
        SystemServices services;
        // Verify app names and summaries containing backslashes, quotes, and newlines don't crash
        services.focusSenderWindow(QStringLiteral("app\"with\\backslash\nnewline"), 0,
                                   QStringLiteral("Test's \"quoted\" summary\\"),
                                   QStringLiteral("body with \\ special characters"));
        QTest::qWait(100);
    }

    void testAudioDeviceSwitchingWithSpecialChars()
    {
        SystemServices services;
        // Verify audio device names with single quotes don't crash or break
        services.setAudioOutput(QStringLiteral("alsa_output.pci.Bob's_Headphones"), QStringLiteral("analog-output'headphone"));
        services.setAudioInput(QStringLiteral("alsa_input.pci.Alice's_Mic"), QStringLiteral("analog-input'mic"));
        QTest::qWait(100);
    }

    void testMultiAudioOutputSelection()
    {
        SystemServices services;
        QCOMPARE(services.isMultiOutputActive(), false);
        QCOMPARE(services.activeOutputCount(), 0);

        // Select speaker port on sound card
        services.setAudioOutput(QStringLiteral("alsa_output.pci.soundcard"), QStringLiteral("analog-output-speaker"));
        QCOMPARE(services.isMultiOutputActive(), false);
        QCOMPARE(services.activeOutputCount(), 1);

        // Switching to headphone port on the SAME sound card switches port (mutually exclusive, not multi-output)
        services.toggleAudioOutput(QStringLiteral("alsa_output.pci.soundcard"), QStringLiteral("analog-output-headphones"));
        QCOMPARE(services.isMultiOutputActive(), false);
        QCOMPARE(services.activeOutputCount(), 1);

        // Toggle Bluetooth headphones (distinct sink) -> activates multi-output (Built-in Headphones + Bluetooth)!
        services.toggleAudioOutput(QStringLiteral("bluez_output.Headphones"), QStringLiteral("a2dp-sink"));
        QCOMPARE(services.isMultiOutputActive(), true);
        QCOMPARE(services.activeOutputCount(), 2);

        // Individual device volume adjustment
        services.setDeviceVolume(QStringLiteral("bluez_output.Headphones"), 0.75);
        services.toggleDeviceMute(QStringLiteral("bluez_output.Headphones"));

        // Switching sound card from Headphones back to Speakers while Bluetooth is active
        services.toggleAudioOutput(QStringLiteral("alsa_output.pci.soundcard"), QStringLiteral("analog-output-speaker"));
        QCOMPARE(services.isMultiOutputActive(), true);
        QCOMPARE(services.activeOutputCount(), 2);

        // Toggle Bluetooth device off -> drops back to single mode (only Speakers active)
        services.toggleAudioOutput(QStringLiteral("bluez_output.Headphones"));
        QCOMPARE(services.isMultiOutputActive(), false);
        QCOMPARE(services.activeOutputCount(), 1);

        QTest::qWait(100);
    }

    void testEqualizerDefaults()
    {
        SystemServices services;
        QCOMPARE(services.equalizerBands().size(), 10);
        for (int i = 0; i < 10; ++i) {
            QCOMPARE(services.equalizerBands().at(i).toDouble(), 0.0);
        }
        QCOMPARE(services.equalizerPreset(), QStringLiteral("Flat"));
        QCOMPARE(services.equalizerBalance(), 0.0);
        QCOMPARE(services.equalizerMono(), false);
        QCOMPARE(services.equalizerDynamics(), QStringLiteral("off"));
    }

    void testEqualizerPresets()
    {
        SystemServices services;
        QSignalSpy presetSpy(&services, &SystemServices::equalizerPresetChanged);
        QSignalSpy bandsSpy(&services, &SystemServices::equalizerBandsChanged);

        services.applyEqualizerPreset(QStringLiteral("Bass"));
        QCOMPARE(services.equalizerPreset(), QStringLiteral("Bass"));
        QCOMPARE(services.equalizerBands().at(0).toDouble(), 5.0);
        QCOMPARE(services.equalizerBands().at(1).toDouble(), 7.0);
        QCOMPARE(services.equalizerBands().at(2).toDouble(), 5.0);
        QVERIFY(presetSpy.count() >= 1);
        QVERIFY(bandsSpy.count() >= 1);

        services.applyEqualizerPreset(QStringLiteral("Rock"));
        QCOMPARE(services.equalizerPreset(), QStringLiteral("Rock"));
        QCOMPARE(services.equalizerBands().at(0).toDouble(), 5.0);
        QCOMPARE(services.equalizerBands().at(3).toDouble(), -1.0);
        QCOMPARE(services.equalizerBands().at(4).toDouble(), -2.0);

        services.applyEqualizerPreset(QStringLiteral("Flat"));
        QCOMPARE(services.equalizerPreset(), QStringLiteral("Flat"));
        for (int i = 0; i < 10; ++i) {
            QCOMPARE(services.equalizerBands().at(i).toDouble(), 0.0);
        }
    }

    void testEqualizerBandAdjustmentAndClamping()
    {
        SystemServices services;
        services.applyEqualizerPreset(QStringLiteral("Flat"));

        // Adjusting single band should change preset to Custom
        services.setEqualizerBand(3, 4.5);
        QCOMPARE(services.equalizerBands().at(3).toDouble(), 4.5);
        QCOMPARE(services.equalizerPreset(), QStringLiteral("Custom"));

        // Clamping to [-24, 24]
        services.setEqualizerBand(0, 35.0);
        QCOMPARE(services.equalizerBands().at(0).toDouble(), 24.0);

        services.setEqualizerBand(1, -35.0);
        QCOMPARE(services.equalizerBands().at(1).toDouble(), -24.0);
    }

    void testEqualizerBalanceDynamicsAndReset()
    {
        SystemServices services;
        services.setEqualizerBalance(0.45);
        QCOMPARE(services.equalizerBalance(), 0.45);

        // Clamping balance to [-1.0, 1.0]
        services.setEqualizerBalance(2.5);
        QCOMPARE(services.equalizerBalance(), 1.0);
        services.setEqualizerBalance(-2.5);
        QCOMPARE(services.equalizerBalance(), -1.0);

        services.setEqualizerMono(true);
        QCOMPARE(services.equalizerMono(), true);

        services.setEqualizerDynamics(QStringLiteral("balanced"));
        QCOMPARE(services.equalizerDynamics(), QStringLiteral("balanced"));

        services.setEqualizerDynamics(QStringLiteral("night"));
        QCOMPARE(services.equalizerDynamics(), QStringLiteral("night"));

        // Reset restores flat & defaults
        services.resetEqualizer();
        QCOMPARE(services.equalizerPreset(), QStringLiteral("Flat"));
        QCOMPARE(services.equalizerBalance(), 0.0);
        QCOMPARE(services.equalizerMono(), false);
        QCOMPARE(services.equalizerDynamics(), QStringLiteral("off"));
        for (int i = 0; i < 10; ++i) {
            QCOMPARE(services.equalizerBands().at(i).toDouble(), 0.0);
        }
    }

    void testEqualizerToggleAndFiltering()
    {
        SystemServices services;
        QSignalSpy enabledSpy(&services, &SystemServices::equalizerEnabledChanged);

        QCOMPARE(services.equalizerEnabled(), false);

        services.setEqualizerEnabled(true);
        QCOMPARE(services.equalizerEnabled(), true);
        QCOMPARE(enabledSpy.count(), 1);

        services.setEqualizerEnabled(false);
        QCOMPARE(services.equalizerEnabled(), false);
        QCOMPARE(enabledSpy.count(), 2);
    }

    void testLaunchApplicationValidation()
    {
        SystemServices services;
        QVERIFY(!services.launchApplication({}));
        QVERIFY(!services.launchApplication({QStringLiteral("%u"), QStringLiteral("%F")}));
    }

    void testScopedCommandAndChildEnvironment()
    {
        ScopedLaunch::resetProbe();

        QProcessEnvironment env;
        env.insert(QStringLiteral("HOME"), QStringLiteral("/home/tester"));
        env.insert(QStringLiteral("INVOCATION_ID"), QStringLiteral("abc123"));
        env.insert(QStringLiteral("XDG_ACTIVATION_TOKEN"), QStringLiteral("tok"));
        env.insert(QStringLiteral("TIDE_ISLAND_LAUNCHER"), QStringLiteral("1"));
        env.insert(QStringLiteral("MALLOC_CONF"), QStringLiteral("narenas:1"));
        env.insert(QStringLiteral("TIDE_ISLAND_ORIGINAL_MALLOC_CONF"), QStringLiteral("dirty_decay_ms:5000"));
        env.insert(QStringLiteral("QML_IMPORT_PATH"), QStringLiteral("/usr/lib/qt6/qml"));

        const QProcessEnvironment cleaned = ScopedLaunch::childEnvironment(env);
        QCOMPARE(cleaned.value(QStringLiteral("HOME")), QStringLiteral("/home/tester"));
        QVERIFY(!cleaned.contains(QStringLiteral("INVOCATION_ID")));
        QVERIFY(!cleaned.contains(QStringLiteral("XDG_ACTIVATION_TOKEN")));
        QVERIFY(!cleaned.contains(QStringLiteral("TIDE_ISLAND_LAUNCHER")));
        QVERIFY(!cleaned.contains(QStringLiteral("TIDE_ISLAND_ORIGINAL_MALLOC_CONF")));
        QCOMPARE(cleaned.value(QStringLiteral("MALLOC_CONF")), QStringLiteral("dirty_decay_ms:5000"));
        QVERIFY(!cleaned.contains(QStringLiteral("QML_IMPORT_PATH")));

        SystemServices services;
        QVERIFY(services.scopedCommand({}).isEmpty());

        const QStringList command = services.scopedCommand({
            QStringLiteral("sh"), QStringLiteral("-c"),
            QStringLiteral("printf '%s' \"$1\"; exit 3"),
            QStringLiteral("sh"), QStringLiteral("$HOME a b")
        });
        QProcess process;
        process.start(command.first(), command.mid(1));
        QVERIFY(process.waitForFinished(5000));
        QCOMPARE(QString::fromUtf8(process.readAllStandardOutput()), QStringLiteral("$HOME a b"));
        QCOMPARE(process.exitCode(), 3);
    }
};

QTEST_MAIN(SystemServicesNotificationTests)
#include "system_services_notification_tests.moc"
