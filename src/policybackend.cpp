// SPDX-License-Identifier: BSD-3-Clause
// Copyright 2024-2026 Nitrux Latinoamericana S.C.

#include "policybackend.h"
#include "androidapk.h"
#include "waydroidinitializer.h"

#include <KLocalizedString>
#include <MauiKit4/Core/mauiapp.h>

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QVariant>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQmlAbstractUrlInterceptor>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QThread>
#include <cerrno>
#include <fcntl.h>
#include <functional>
#include <memory>
#include <optional>
#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

static QString readText(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

static bool graphical()
{
    return !qEnvironmentVariableIsEmpty("DISPLAY") || !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY");
}

// MauiKit registers resource URLs even when its QML files are installed on disk.
class MauiControlUrls final : public QQmlAbstractUrlInterceptor
{
public:
    explicit MauiControlUrls(const QStringList &importPaths) : paths(importPaths) {}

    QUrl intercept(const QUrl &url, DataType) override
    {
        const QString path = url.path();
        if (url.scheme() != u"qrc"_s || !path.startsWith(u"/qt/qml/org/mauikit/controls/"_s)
            || QFile::exists(u":"_s + path))
            return url;
        const QString relative = path.mid(QStringLiteral("/qt/qml/").size());
        for (const auto &root : paths) {
            if (!QDir::isAbsolutePath(root) || root.startsWith(u':'))
                continue;
            const QString file = QDir(root).filePath(relative);
            if (QFileInfo(file).isFile())
                return QUrl::fromLocalFile(file);
        }
        return url;
    }

private:
    const QStringList paths;
};

enum class DialogResult { Failed, Closed, Accepted };

using ApkReport = std::function<void(const QString &)>;
static QString waydroidImageType();
static bool waydroidInitialized();
static int runApkInstall(const QFileInfo &file, const ApkReport &report, bool *submitted = nullptr, bool *verified = nullptr, bool setupOnly = false, const QString &selectedImage = {});

static DialogResult dialog(const QString &component, const QString &subject = {}, const QVariantList &hardware = {}, const QString &icon = {}, const QString &apkPath = {}, bool setupOnly = false, bool mockWaydroid = false)
{
    int argc = 1;
    char name[] = "hcvl";
    char *argv[] = {name, nullptr};
    QGuiApplication app(argc, argv);
    const QString windowIcon = apkPath.isEmpty() ? u"system-help"_s : u"application-vnd.android.package-archive"_s;
    app.setWindowIcon(QIcon::fromTheme(windowIcon));
    app.setOrganizationName(u"Nitrux"_s);
    app.setOrganizationDomain(u"nitrux.org"_s);
    app.setDesktopFileName(u"org.nitrux.hcvl"_s);
    KLocalizedString::setApplicationDomain("hcvl");
    MauiApp::instance()->setIconName(windowIcon);
    QQmlApplicationEngine engine;
    MauiControlUrls controls(engine.importPathList());
    engine.addUrlInterceptor(&controls);
    engine.rootContext()->setContextProperty(u"packageIcon"_s, icon);
    engine.rootContext()->setContextProperty(u"subject"_s, subject);
    engine.rootContext()->setContextProperty(u"hardwareRows"_s, hardware);
    QString vxm;
    if (component == u"WindowsPackageDialog"_s) {
        vxm = QStandardPaths::findExecutable(u"vxm-gui"_s);
        engine.rootContext()->setContextProperty(u"vxmAvailable"_s, !vxm.isEmpty());
    }
    int apkResult = 1;
    std::unique_ptr<ApkWorker> worker;
    if (mockWaydroid || setupOnly || !apkPath.isEmpty()) {
        worker = std::make_unique<ApkWorker>();
        worker->install = [&] {
            bool submitted = false;
            bool verified = false;
            const auto report = [&](const QString &message) {
                QTextStream(stderr) << message << '\n';
                QMetaObject::invokeMethod(&engine, [&engine, message] {
                    engine.rootObjects().first()->setProperty("installStatus", message);
                }, Qt::QueuedConnection);
                if (mockWaydroid)
                    return;
                QProcess::execute(u"/usr/bin/notify-send"_s, {u"-a"_s, i18n("System Message"), u"HCVL"_s, message});
            };
            if (mockWaydroid) {
                for (const auto &message : {i18n("Setting up Waydroid. Downloading Android images may take several minutes."),
                                            i18n("Waiting for Waydroid to start Android.")}) {
                    report(message);
                    for (int tick = 0; tick < 40; ++tick) {
                        if (worker->isInterruptionRequested()) {
                            report(i18n("Installation cancelled."));
                            return;
                        }
                        QThread::msleep(100);
                    }
                }
                Q_EMIT worker->installationVerified();
                return;
            }
            apkResult = runApkInstall(QFileInfo(apkPath), [&](const QString &message) {
                if (!worker->isInterruptionRequested())
                    report(message);
            }, &submitted, &verified, setupOnly, worker->selectedImage);
            if (worker->isInterruptionRequested()) {
                apkResult = 1;
                report(submitted ? i18n("Cancelled. Android may already have installed the APK. Check Waydroid.")
                                 : i18n("Installation cancelled."));
            } else if (verified) {
                Q_EMIT worker->installationVerified();
            }
        };
    }
    engine.rootContext()->setContextProperty(u"apkWorker"_s, worker.get());
    if (component == u"WaydroidDialog"_s) {
        const bool firstRun = mockWaydroid || (setupOnly && !QFileInfo::exists(u"/var/lib/waydroid/waydroid.cfg"_s));
        QString installedImage;
        if (firstRun && waydroidInitialized()) {
            const QSettings config(u"/var/lib/waydroid/waydroid.cfg"_s, QSettings::IniFormat);
            installedImage = QFileInfo(config.value(u"waydroid/system_ota"_s).toString()).baseName();
        }
        engine.rootContext()->setContextProperty(u"installedImage"_s, installedImage);
        engine.rootContext()->setContextProperty(u"preferredImage"_s, firstRun ? waydroidImageType() : QString());
    }
    engine.load(QUrl(u"qrc:/qml/views/"_s + component + u".qml"_s));
    if (engine.rootObjects().isEmpty()) {
        engine.removeUrlInterceptor(&controls);
        return DialogResult::Failed;
    }
    app.exec();
    if (worker)
        worker->wait();
    engine.removeUrlInterceptor(&controls);
    if (worker && !mockWaydroid && apkResult != 0)
        return DialogResult::Failed;
    const bool accepted = engine.rootObjects().first()->property("accepted").toBool();
    if (accepted && !vxm.isEmpty() && !QProcess::startDetached(vxm, {}))
        return DialogResult::Failed;
    return accepted ? DialogResult::Accepted : DialogResult::Closed;
}

static QString output(const QString &program, const QStringList &args = {})
{
    QProcess process;
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"LC_ALL"_s, u"C"_s);
    process.setProcessEnvironment(environment);
    process.start(program, args);
    if (!process.waitForFinished(-1) || process.exitCode() != 0)
        return {};
    return QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
}

// Notifications are sent before any dialog creates a QGuiApplication.
// Keep an application alive while translating and sending their arguments.
static int notify(const QString &program, const std::function<QStringList()> &arguments)
{
    int argc = 1;
    char name[] = "hcvl";
    char *argv[] = {name, nullptr};
    QCoreApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("hcvl");
    return QProcess::execute(program, arguments());
}

static void logEvent(const QString &file, const QString &event)
{
    QDir().mkpath(u"/var/log/nitrux"_s);
    QFile log(u"/var/log/nitrux/"_s + file);
    if (log.open(QIODevice::WriteOnly | QIODevice::Append)) {
        const QString user = qEnvironmentVariableIsEmpty("SUDO_USER")
            ? qEnvironmentVariable("USER") : qEnvironmentVariable("SUDO_USER");
        const auto now = QDateTime::currentDateTime();
        QTextStream(&log) << now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODate)
            << ' ' << event << " USER: " << user << '\n';
    }
}

static QString terminalMessage(const QString &name)
{
    QString dist = QRegularExpression(u"(?m)^PRETTY_NAME=([^\n]+)"_s).match(readText(u"/etc/os-release"_s)).captured(1);
    dist.remove(u'"');
    QString text = u"\n"
        u"                          =\n"
        u"                          =     .\n"
        u"                          =     .:::\n"
        u"::+.      ....:......     =         :::\n"
        u"%+-#=  ..:    :-:    .    =            :::.\n"
        u"--#-=-- --    .:#---.     =            .=#%#=\n"
        u"- .**=#= :      *    .    =         :+#%%%#=.\n"
        u"-   -# =#.    --     .    =      :+%%%%*-.\n"
        u"        ..  ..  ....      =   -+%%%%*-\n"
        u"                          =-*%%%%+:\n"
        u"                          +%%#+:\n"
        u"\n"
        u"\n"
        u"$dist\n"
        u"\n"
        u"$copyright\n"
        u"\n"
        u"\n"_s;
    if (name == u"package"_s) {
        text += u"\033[1;33m######################################################\033[0m\n"
            u"\033[1;33m# $package_warning #\033[0m\n"
            u"\033[1;33m######################################################\033[0m\n"
            u"\n"
            u"$package_message\n"
            u"\n"
            u"$package_advice\n"_s;
    } else {
        text += u"\033[1;33m#####################################################\033[0m\n"
            u"\033[1;33m# $header #\033[0m\n"
            u"\033[1;33m#####################################################\033[0m\n"
            u"\n"
            u"$message\n"
            u"\n"
            u"$package_message\n"
            u"\n"
            u"$general_advice\n"_s;
    }
    text += u"\n"
        u"$documentation_label\n"
        u"  \033[1;37m\033[4m$software_management_url\033[0m\033[0m\n"
        u"\n"_s;
    return text.replace(u"$package_warning"_s, i18n("Usage of $CMD is not supported on the host system."))
        .replace(u"$package_message"_s, i18n("Nitrux focuses on user-centric, rootless software management."))
        .replace(u"$package_advice"_s, i18n("Use AppBoxes, Flatpak, or Distrobox for tasks requiring a package manager, such as compiling or workflow transition."))
        .replace(u"$general_advice"_s, i18n("Use AppBoxes, Flatpak, or Distrobox."))
        .replace(u"$documentation_label"_s, i18n("For details, see the documentation:"))
        .replace(u"$copyright"_s, i18n("(c) %1 Some Rights Reserved. Made by %2", QString::number(QDate::currentDate().year()), u"Nitrux Latinoamericana S.C."_s))
        .replace(u"$software_management_url"_s, u"https://nxos.org/documentation/software-management/appfinder/"_s)
        .replace(u"$dist"_s, dist.isEmpty() ? u"Nitrux"_s : dist);
}

int packagePolicy(const QString &cmd)
{
    if (access("/var/log", W_OK) == 0)
        logEvent(u"hcvl-pkg-manager.log"_s, u"BLOCKED: "_s + cmd);
    if (geteuid() != 0 && graphical())
        dialog(u"PackageManagerDialog"_s, cmd);
    else
        QTextStream(stdout) << terminalMessage(u"package"_s).replace(u"$CMD"_s, cmd);
    return 1;
}

static int runSandboxedAppImage(const QFileInfo &file, bool gui)
{
    // Copy the image into the sandbox with execute permission. The downloaded
    // file and its containing directory never need to be mounted or modified.
    QStringList args = {
        u"--unshare-all"_s, u"--unshare-user"_s, u"--disable-userns"_s, u"--new-session"_s,
        u"--cap-drop"_s, u"ALL"_s, u"--clearenv"_s,
        u"--ro-bind"_s, u"/usr"_s, u"/usr"_s,
        u"--ro-bind-try"_s, u"/bin"_s, u"/bin"_s,
        u"--ro-bind-try"_s, u"/lib"_s, u"/lib"_s,
        u"--ro-bind-try"_s, u"/lib64"_s, u"/lib64"_s,
        u"--ro-bind-try"_s, u"/etc/fonts"_s, u"/etc/fonts"_s,
        u"--proc"_s, u"/proc"_s, u"--dev"_s, u"/dev"_s,
        u"--tmpfs"_s, u"/tmp"_s, u"--dir"_s, u"/home/user"_s,
        u"--perms"_s, u"0700"_s, u"--dir"_s, u"/run/user/app"_s,
        u"--setenv"_s, u"XDG_RUNTIME_DIR"_s, u"/run/user/app"_s,
        u"--setenv"_s, u"HOME"_s, u"/home/user"_s,
        u"--setenv"_s, u"PATH"_s, u"/usr/bin:/bin"_s,
        u"--setenv"_s, u"APPIMAGE_EXTRACT_AND_RUN"_s, u"1"_s,
        u"--chdir"_s, u"/home/user"_s
    };

    const QString display = qEnvironmentVariable("WAYLAND_DISPLAY");
    const QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (!display.isEmpty() && (QDir::isAbsolutePath(display) || QDir::isAbsolutePath(runtime))) {
        const QString socket = QDir(runtime).filePath(display);
        struct stat info {};
        if (::stat(QFile::encodeName(socket).constData(), &info) == 0 && S_ISSOCK(info.st_mode))
            args << u"--ro-bind"_s << socket << u"/run/user/app/wayland-0"_s
                 << u"--setenv"_s << u"WAYLAND_DISPLAY"_s << u"wayland-0"_s;
    }

    QFile image(file.absoluteFilePath());
    if (!image.open(QIODevice::ReadOnly)) {
        QTextStream(stderr) << image.errorString() << '\n';
        if (gui)
            notify(u"/usr/bin/notify-send"_s, [&] { return QStringList{u"-a"_s, i18n("System Message"), u"HCVL"_s, image.errorString()}; });
        return 1;
    }

    const bool hasTerminal = isatty(STDIN_FILENO);
    if (hasTerminal)
        args << u"--setenv"_s << u"TERM"_s << qEnvironmentVariable("TERM", u"xterm"_s);

    const int imageFd = image.handle();
    args << u"--perms"_s << u"0555"_s << u"--file"_s << QString::number(imageFd) << u"/app/image"_s
         << u"--"_s << u"/app/image"_s;
    QProcess process;
    // Bubblewrap consumes the image descriptor during setup. Keep stdin for the application.
    process.setChildProcessModifier([&process, imageFd] {
        if (fcntl(imageFd, F_SETFD, 0) == -1)
            process.failChildProcessModifier("inherit AppImage descriptor", errno);
    });
    if (hasTerminal)
        process.setInputChannelMode(QProcess::ForwardedInputChannel);
    else
        process.setStandardInputFile(QProcess::nullDevice());
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.start(u"/usr/bin/bwrap"_s, args);
    if (process.waitForFinished(-1) && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0)
        return 0;

    if (gui) {
        notify(u"/usr/bin/notify-send"_s, [&] {
            const QString message = i18n("The AppImage could not start or exited with an error in the sandbox.");
            QTextStream(stderr) << message << '\n';
            return QStringList{u"-a"_s, i18n("System Message"), u"HCVL"_s, message};
        });
    } else {
        QTextStream(stderr) << i18n("The AppImage could not start or exited with an error in the sandbox.") << '\n';
    }
    return process.exitCode() > 0 ? process.exitCode() : 1;
}

static bool isLiveSession()
{
    QFile commandLine(QStringLiteral("/proc/cmdline"));
    if (commandLine.open(QIODevice::ReadOnly)
        && commandLine.readAll().simplified().split(' ').contains(QByteArrayLiteral("boot=casper")))
        return true;

    const QStringList directories {
        QStringLiteral("/cdrom/casper"),
        QStringLiteral("/run/live/medium/casper"),
        QStringLiteral("/run/initramfs/live/casper")
    };
    for (const QString &directory : directories) {
        const QDir dir(directory);
        if (!dir.entryList({QStringLiteral("*.squashfs"), QStringLiteral("*.dwarfs")},
                           QDir::Files).isEmpty())
            return true;
    }
    return false;
}

static bool isVirtualMachine(const QString &cpu)
{
    const QRegularExpression vm(u"VirtualBox|VMware|KVM|Bochs|QEMU|Standard PC|Virtual Machine"_s,
                                QRegularExpression::CaseInsensitiveOption);
    return cpu.contains(u"hypervisor"_s) || vm.match(readText(u"/sys/class/dmi/id/product_name"_s)).hasMatch();
}

static bool waydroidUnavailable()
{
    return isLiveSession() || isVirtualMachine(readText(u"/proc/cpuinfo"_s));
}

static int reportWaydroidUnavailable(bool gui)
{
    const QString message = i18n("Waydroid does not work in Nitrux Live sessions or virtual machines.");
    if (gui)
        dialog(u"WaydroidDialog"_s, message);
    else
        QTextStream(stderr) << message << '\n';
    return 1;
}

static QString waydroidImageType()
{
    const QSettings config(u"/var/lib/waydroid/waydroid.cfg"_s, QSettings::IniFormat);
    const auto ota = config.value(u"waydroid/system_ota"_s).toString();
    const QSettings channels(u"/usr/share/waydroid-extra/channels.cfg"_s, QSettings::IniFormat);
    const QSettings preference(u"/etc/maui-settings/waydroid.conf"_s, QSettings::IniFormat);
    const auto fallback = preference.value(u"waydroid/image"_s, channels.value(u"channels/system_type"_s));
    const auto type = ota.isEmpty() ? fallback.toString() : QFileInfo(ota).baseName();
    return type == u"GAPPS"_s || type == u"FOSS"_s ? type : u"VANILLA"_s;
}

static bool waydroidInitialized()
{
    const auto config = u"/var/lib/waydroid/waydroid.cfg"_s;
    if (!QFileInfo(config).isFile() || !QFileInfo(u"/var/lib/waydroid/rootfs"_s).isDir())
        return false;
    const QSettings settings(config, QSettings::IniFormat);
    const QDir images(settings.value(u"waydroid/images_path"_s, u"/var/lib/waydroid/images"_s).toString());
    return QFileInfo(images, u"system.img"_s).size() > 0 && QFileInfo(images, u"vendor.img"_s).size() > 0;
}

int launchWaydroid()
{
    if (waydroidUnavailable())
        return reportWaydroidUnavailable(geteuid() != 0 && graphical());
    if (geteuid() != 0 && graphical() && !waydroidInitialized()
        && dialog(u"WaydroidDialog"_s, {}, {}, {}, {}, true) != DialogResult::Accepted)
        return 1;
    execl("/usr/bin/waydroid", "waydroid", "show-full-ui", static_cast<char *>(nullptr));
    return 1;
}

void ApkWorker::openWaydroid()
{
    QProcess::startDetached(u"/usr/bin/waydroid"_s, {u"show-full-ui"_s});
}

static int installApk(const QFileInfo &file, bool gui)
{
    if (geteuid() == 0) {
        QTextStream(stderr) << i18n("Install APKs as a desktop user.") << '\n';
        return 1;
    }
    if (waydroidUnavailable())
        return reportWaydroidUnavailable(gui);
    if (gui)
        return dialog(u"ApkPackageDialog"_s, file.fileName(), {}, {}, file.absoluteFilePath()) == DialogResult::Accepted ? 0 : 1;

    QTextStream prompt(stderr);
    if (!isatty(STDIN_FILENO)) {
        prompt << i18n("Installation requires confirmation in a terminal.") << '\n';
        return 1;
    }
    prompt << i18n("Install %1 in Waydroid? First use downloads Android images and requires administrator approval. [y/N] ", file.fileName()) << Qt::flush;
    const QString answer = QTextStream(stdin).readLine().trimmed().toLower();
    if (answer != u"y"_s && answer != u"yes"_s)
        return 1;
    return runApkInstall(file, [](const QString &message) { QTextStream(stderr) << message << '\n'; });
}

static bool apkCancelled()
{
    return QThread::currentThread()->isInterruptionRequested();
}

static bool waitForApkProcess(QProcess &process, int timeout, bool initializer = false)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (process.state() != QProcess::NotRunning) {
        if (apkCancelled() || (timeout >= 0 && elapsed.elapsed() >= timeout)) {
            if (initializer)
                process.closeWriteChannel();
            else
                process.terminate();
            if (!process.waitForFinished(initializer ? 30000 : 1000)) {
                process.kill();
                process.waitForFinished();
            }
            return false;
        }
        process.waitForFinished(100);
    }
    return !apkCancelled() && process.error() != QProcess::FailedToStart
        && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
}

static int runApkInstall(const QFileInfo &file, const ApkReport &report, bool *submitted, bool *verified, bool setupOnly, const QString &selectedImage)
{
    const QString waydroid = u"/usr/bin/waydroid"_s;
    if (!QFileInfo(waydroid).isExecutable()) {
        report(i18n("Install Waydroid and waydroid-openrc before installing Android applications."));
        return 1;
    }
    const auto apkOutput = [](const QString &program, const QStringList &args, int timeout) {
        if (apkCancelled())
            return QString();
        QProcess process;
        process.start(program, args);
        return waitForApkProcess(process, timeout) ? QString::fromUtf8(process.readAllStandardOutput()).trimmed() : QString();
    };
    if (!waydroidInitialized()) {
        report(i18n("Setting up Waydroid. Downloading Android images may take several minutes."));
        if (apkCancelled())
            return 1;
        bool ready;
        const auto helper = u"/usr/libexec/maui-settings-waydroid"_s;
        if (QFileInfo::exists(u"/var/lib/waydroid/waydroid.cfg"_s) && QFileInfo(helper).isExecutable()) {
            QProcess recovery;
            recovery.start(u"/usr/bin/pkexec"_s, {helper, u"install"_s, waydroidImageType()});
            ready = waitForApkProcess(recovery, -1, true);
        } else if (submitted) {
            WaydroidInitializer initializer;
            ready = initializer.initialize(selectedImage.isEmpty() ? waydroidImageType() : selectedImage);
        } else {
            ready = QProcess::execute(u"/usr/bin/pkexec"_s, {waydroid, u"init"_s, u"-s"_s, waydroidImageType()}) == 0;
        }
        if (!ready || !waydroidInitialized()) {
            report(i18n("Waydroid setup was cancelled or failed."));
            return 1;
        }
    }

    report(i18n("Waiting for Waydroid to start Android."));
    const QString status = apkOutput(waydroid, {u"status"_s}, 10000);
    if (apkCancelled())
        return 1;
    if (!status.contains(u"Session:\tRUNNING"_s)
        && !QProcess::startDetached(waydroid, {u"session"_s, u"start"_s})) {
        report(i18n("Could not start the Waydroid session."));
        return 1;
    }

    QElapsedTimer timer;
    timer.start();
    while (!apkCancelled() && timer.elapsed() < 120000) {
        QProcess probe;
        probe.start(waydroid, {u"prop"_s, u"get"_s, u"sys.boot_completed"_s});
        if (waitForApkProcess(probe, 5000) && probe.readAllStandardOutput().trimmed() == "1") {
            if (setupOnly) {
                *verified = true;
                return 0;
            }
            // Listing applications is best-effort. It must never prevent sideloading.
            const auto apps = [&]() -> std::optional<QSet<QString>> {
                QProcess list;
                list.start(waydroid, {u"app"_s, u"list"_s});
                if (!waitForApkProcess(list, 5000))
                    return std::nullopt;
                const QString prefix = u"packageName: "_s;
                QSet<QString> packages;
                const auto lines = QString::fromUtf8(list.readAllStandardOutput()).split(u'\n');
                for (const auto &line : lines) {
                    if (line.startsWith(prefix))
                        packages.insert(line.mid(prefix.size()).trimmed());
                }
                if (packages.isEmpty() && !list.readAllStandardError().trimmed().isEmpty())
                    return std::nullopt;
                return packages;
            };
            const auto before = apps();
            report(i18n("Installing %1 in Waydroid…", file.fileName()));
            if (apkCancelled())
                return 1;
            QProcess install;
            if (submitted)
                *submitted = true;
            install.start(waydroid, {u"app"_s, u"install"_s, file.absoluteFilePath()});
            if (!waitForApkProcess(install, 120000)) {
                report(i18n("Waydroid reported a problem installing the APK. Check the Waydroid log."));
                return 1;
            }
            // Waydroid writes both progress and errors to stderr even on a zero exit.
            const QByteArray diagnostics = install.readAllStandardError().trimmed();
            if (!diagnostics.isEmpty())
                QTextStream(stderr) << QString::fromLocal8Bit(diagnostics) << '\n';
            if (diagnostics.contains("Failed to") || diagnostics.contains("session is stopped")
                || diagnostics.contains("Failed with code")) {
                report(i18n("Waydroid reported a problem installing the APK. Check the Waydroid log."));
                return 1;
            }
            report(i18n("Checking whether the app is installed in Waydroid…"));
            const QString package = apkCancelled() ? QString() : androidPackage(file);
            for (int attempt = 0; !package.isEmpty() && !apkCancelled() && attempt < 15; ++attempt) {
                const auto after = apps();
                if (after && after->contains(package)) {
                    if (verified)
                        *verified = true;
                    if (before && before->contains(package))
                        report(i18n("%1 was already installed in Waydroid. The update could not be verified.", package));
                    else
                        report(i18n("%1 is installed in Waydroid.", package));
                    return 0;
                }
                QThread::sleep(1);
            }
            report(i18n("APK sent to Waydroid. Installation could not be verified."));
            return 0;
        }
        QThread::sleep(1);
    }
    report(i18n("Android did not become ready. Check the waydroid-openrc service and your Wayland session."));
    return 1;
}

int intercept(const QString &path)
{
    QFileInfo file(path);
    if (path.isEmpty() || !file.exists()) {
        QTextStream(stdout) << (path.isEmpty() ? i18n("Usage: hcvl -f <filename>")
                                               : i18n("Error: File not found: %1", path)) << '\n';
        return 1;
    }
    const QString mime = output(u"file"_s, {u"--mime-type"_s, u"-b"_s, u"--"_s, path});
    const QString name = file.fileName();
    const bool package = mime == u"application/vnd.debian.binary-package"_s
        || mime == u"application/x-debian-package"_s || mime == u"application/x-rpm"_s;
    const bool appImage = mime == u"application/x-iso9660-appimage"_s || mime == u"application/vnd.appimage"_s;
    const bool gui = geteuid() != 0 && graphical();
    const QString lowerName = name.toLower();
    QString packageView;
    if (package || lowerName.endsWith(u".deb"_s) || lowerName.endsWith(u".rpm"_s))
        packageView = u"LegacyPackageDialog"_s;
    else if (mime == u"application/vnd.flatpak.ref"_s || lowerName.endsWith(u".flatpakref"_s))
        packageView = u"FlatpakReferenceDialog"_s;
    else if (mime == u"application/vnd.flatpak.repo"_s || lowerName.endsWith(u".flatpakrepo"_s))
        packageView = u"FlatpakRepositoryDialog"_s;
    else if (mime == u"application/vnd.flatpak"_s || lowerName.endsWith(u".flatpak"_s))
        packageView = u"FlatpakBundleDialog"_s;
    else if (mime == u"application/vnd.snap"_s || lowerName.endsWith(u".snap"_s))
        packageView = u"SnapPackageDialog"_s;
    else if (mime == u"application/vnd.microsoft.portable-executable"_s
             || mime == u"application/x-ms-dos-executable"_s || mime == u"application/x-msdownload"_s
             || mime == u"application/x-msi"_s || lowerName.endsWith(u".exe"_s) || lowerName.endsWith(u".msi"_s))
        packageView = u"WindowsPackageDialog"_s;
    else if (mime == u"application/vnd.android.package-archive"_s || lowerName.endsWith(u".apk"_s)
             || lowerName.endsWith(u".apks"_s) || lowerName.endsWith(u".xapk"_s))
        packageView = u"ApkPackageDialog"_s;
    else if (lowerName.endsWith(u".pkg.tar.zst"_s) || lowerName.endsWith(u".pkg.tar.xz"_s)
             || lowerName.endsWith(u".pkg.tar.gz"_s))
        packageView = u"ArchPackageDialog"_s;
    else if (lowerName.endsWith(u".run"_s) || lowerName.endsWith(u".bin"_s))
        packageView = u"ExecutableInstallerDialog"_s;
    if (!appImage && !packageView.isEmpty()) {
        const bool legacy = packageView == u"LegacyPackageDialog"_s;
        const bool containerPackage = legacy || packageView == u"ArchPackageDialog"_s;
        const bool informational = packageView == u"SnapPackageDialog"_s || packageView == u"WindowsPackageDialog"_s
            || packageView == u"ApkPackageDialog"_s || packageView == u"ExecutableInstallerDialog"_s;
        logEvent(u"hcvl-file-interceptor.log"_s,
                 (legacy ? u"BLOCKED: LEGACY_PKG FILE: "_s : u"PACKAGE FILE: "_s) + name);
        if (packageView == u"ApkPackageDialog"_s && !lowerName.endsWith(u".apks"_s)
            && !lowerName.endsWith(u".xapk"_s) && isAndroidApk(file))
            return installApk(file, gui);
        if (gui) {
            const bool rpm = mime == u"application/x-rpm"_s || (!package && lowerName.endsWith(u".rpm"_s));
            if (dialog(packageView, name, {}, rpm ? u"application-x-rpm"_s : QString())
                == DialogResult::Accepted && !informational) {
                const QStringList arguments = containerPackage ? QStringList{u"--distrobox"_s}
                                                                : QStringList{file.absoluteFilePath()};
                if (!QProcess::startDetached(u"/usr/bin/appfinder"_s, arguments)) {
                    QTextStream(stderr) << i18n("Could not open AppFinder for %1.", name) << '\n';
                    return 1;
                }
            }
        } else if (packageView == u"SnapPackageDialog"_s)
            QTextStream(stdout) << i18n("Snap packages require systemd and do not work on Nitrux, which uses OpenRC: %1", name) << '\n';
        else if (packageView == u"WindowsPackageDialog"_s)
            QTextStream(stdout) << i18n("This Windows file requires a separately configured compatibility environment or a Linux alternative: %1", name) << '\n';
        else if (packageView == u"ApkPackageDialog"_s)
            QTextStream(stdout) << i18n("Use the installation tools of the corresponding Android or Alpine environment for this APK file: %1", name) << '\n';
        else if (packageView == u"ExecutableInstallerDialog"_s)
            QTextStream(stdout) << i18n("HCVL does not execute this file. Check the publisher instructions and use a compatible environment: %1", name) << '\n';
        else if (legacy)
            QTextStream(stdout) << terminalMessage(u"legacy"_s).replace(u"$header"_s, i18n("Restricted Format"))
                .replace(u"$message"_s, i18n("Usage of %1 is not supported on the host system.", name));
        else
            QTextStream(stdout) << i18n("Open %1 in AppFinder to review installation support for this format.", name) << '\n';
        return 1;
    }
    if (appImage || path.endsWith(u".AppImage"_s) || path.endsWith(u".appimage"_s)) {
        logEvent(u"hcvl-file-interceptor.log"_s, u"WARNING: UNMANAGED_APPIMAGE FILE: "_s + name);
        if (geteuid() == 0 || !file.isFile()) {
            QTextStream(stderr) << i18n("Select a regular AppImage file and run it as a desktop user.") << '\n';
            return 1;
        }
        if (gui && dialog(u"AppImageDialog"_s, name) != DialogResult::Accepted)
            return 1;
        if (!gui) {
            QTextStream prompt(stderr);
            prompt << i18n("Unmanaged AppImage: %1", name) << '\n';
            if (!isatty(STDIN_FILENO)) {
                prompt << i18n("Execution requires confirmation in a terminal.") << '\n';
                return 1;
            }
            prompt << i18n("Run in a sandbox with a temporary home and no network access? [y/N] ") << Qt::flush;
            const QString answer = QTextStream(stdin).readLine().trimmed().toLower();
            if (answer != u"y"_s && answer != u"yes"_s)
                return 1;
        }
        return runSandboxedAppImage(file, gui);
    }
    execl("/usr/bin/xdg-open", "xdg-open", QFile::encodeName(path).constData(), static_cast<char *>(nullptr));
    return 1;
}

static QString field(const QString &text, const QString &label)
{
    return QRegularExpression(u"(?m)^"_s + QRegularExpression::escape(label) + u":[ \t]*([^\n]*)"_s)
        .match(text).captured(1).trimmed();
}

static DialogResult hardwareDialog(const QString &cpuModel, bool avx2, int cores, int threads,
                                   qint64 ram, const QString &gpu, int vram)
{
    QVariantList rows;
    auto addRow = [&rows](const QString &label, const QString &minimum, const QString &detected, bool low = false) {
        rows.append(QVariantMap{{u"label"_s, label}, {u"minimum"_s, minimum}, {u"detected"_s, detected}, {u"low"_s, low}});
    };
    addRow(i18n("CPU"), i18n("x86_64 with AVX2"), cpuModel);
    addRow(i18n("AVX2 Support"), i18n("Yes"), avx2 ? i18n("Yes") : i18n("No"));
    addRow(i18n("Physical Cores"), i18n("4"), QString::number(cores), cores < 4);
    addRow(i18n("Threads"), i18n("4"), QString::number(threads), threads < 4);
    addRow(i18n("RAM"), i18n("4 GB"), QString::number(ram / 1024.0, 'f', 1) + i18n(" GB"), ram < 4096);
    addRow(i18n("GPU"), i18n("Mesa or NVIDIA (OKM)"), gpu);
    addRow(i18n("VRAM"), i18n("512 MB"), vram ? QString::number(vram) + i18n(" MB") : i18n("Unknown"), vram > 0 && vram < 512);
    return dialog(u"HardwareDialog"_s, {}, rows);
}

int mockDialog(const QString &scenario)
{
    DialogResult result;
    if (scenario == u"hardware"_s)
        result = hardwareDialog(u"Example CPU"_s, true, 2, 4, 2048, u"Example GPU"_s, 256);
    else if (scenario == u"waydroid"_s)
        result = dialog(u"WaydroidDialog"_s, {}, {}, {}, {}, false, true);
    else if (scenario == u"vm"_s)
        result = dialog(u"VirtualMachineDialog"_s);
    else if (scenario == u"package"_s)
        result = dialog(u"PackageManagerDialog"_s, u"apt"_s);
    else if (scenario == u"legacy"_s)
        result = dialog(u"LegacyPackageDialog"_s, u"example.deb"_s);
    else if (scenario == u"appimage"_s)
        result = dialog(u"AppImageDialog"_s, u"example.AppImage"_s);
    else {
        QTextStream(stderr) << i18n("Mock dialogs: appimage, legacy, package, vm, hardware, waydroid") << '\n';
        return 1;
    }
    return result == DialogResult::Failed ? 1 : 0;
}

int systemUseCase()
{
    const QString cpu = readText(u"/proc/cpuinfo"_s);
    if (isVirtualMachine(cpu)) {
        QThread::sleep(5);
        if (notify(u"notify-send"_s, [&] { return QStringList{u"-a"_s, i18n("System Message"), u"-u"_s, u"critical"_s, u"-i"_s, u"dialog-warning"_s,
                u"-w"_s, u"-A"_s, u"Understood="_s + i18n("Understood"), i18n("VM Detected"),
                i18n("Nitrux is running in a Virtual Machine; performance and experience will be severely limited.\n\nDismiss this notification to view the virtualization policy.")}; }) != 0)
            return 1;
        if (graphical())
            dialog(u"VirtualMachineDialog"_s);
        if (QProcess::execute(u"loginctl"_s, {u"reboot"_s}) == 0)
            return 0;
        return QProcess::execute(u"hyprctl"_s, {u"dispatch"_s, u"exit"_s}) == 0 ? 0 : 1;
    }

    const QString topology = output(u"lscpu"_s);
    const int cores = field(topology, u"Core(s) per socket"_s).toInt();
    const int threads = field(topology, u"CPU(s)"_s).toInt();
    const qint64 ram = field(readText(u"/proc/meminfo"_s), u"MemTotal"_s).section(u' ', 0, 0).toLongLong() / 1024;
    const QString nvidia = output(u"nvidia-smi"_s, {u"--query-gpu=gpu_name,memory.total"_s,
        u"--format=csv,noheader,nounits"_s}).section(u'\n', 0, 0);
    QString gpu = nvidia.section(u',', 0, 0).trimmed();
    int vram = nvidia.section(u',', 1, 1).trimmed().toInt();
    if (gpu.isEmpty()) {
        const auto devices = output(u"lspci"_s).split(u'\n').filter(QRegularExpression(
            u"vga|3d|display"_s, QRegularExpression::CaseInsensitiveOption));
        gpu = devices.value(0).section(u": "_s, -1);
        vram = QRegularExpression(u"video memory:\\s*(\\d+)"_s, QRegularExpression::CaseInsensitiveOption)
                   .match(output(u"glxinfo"_s)).captured(1).toInt();
    }
    const bool lowVram = vram > 0 && vram < 512;
    if (ram >= 4096 && cores >= 4 && threads >= 4 && !lowVram)
        return 0;
    if (notify(u"notify-send"_s, [&] { return QStringList{u"-a"_s, i18n("System Message"), u"-u"_s, u"critical"_s, u"--action=Understood="_s + i18n("Understood"),
            u"-i"_s, u"dialog-warning"_s, i18n("System Specs Warning"),
            i18n("This system does not meet the recommended specifications.\n\nDismiss to view details.")}; }) != 0 || !graphical())
        return 1;
    hardwareDialog(field(topology, u"Model name"_s), cpu.contains(u"avx2"_s), cores, threads, ram, gpu, vram);
    return 0;
}
