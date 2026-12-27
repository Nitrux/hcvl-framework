// SPDX-License-Identifier: BSD-3-Clause
#include "waydroidinitializer.h"

#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QSettings>
#include <QThread>
#include <QTimer>

using namespace Qt::StringLiterals;

bool WaydroidInitializer::initialize(const QString &variant, QDBusConnection bus)
{
    const auto service = u"id.waydro.Container"_s;
    const auto path = u"/Initializer"_s;
    const auto interface = u"id.waydro.Initializer"_s;
    if (!bus.isConnected() || QThread::currentThread()->isInterruptionRequested())
        return false;

    // Subscribe before Init so even an immediate completion reaches the worker.
    if (!bus.connect(service, path, interface, u"Finished"_s, this, SLOT(finished()))
        || !bus.connect(service, path, interface, u"Interrupted"_s, this, SLOT(interrupted())))
        return false;
    QDBusServiceWatcher serviceWatcher(service, bus, QDBusServiceWatcher::WatchForUnregistration);
    connect(&serviceWatcher, &QDBusServiceWatcher::serviceUnregistered, this, &WaydroidInitializer::interrupted);

    QSettings channels(u"/usr/share/waydroid-extra/channels.cfg"_s, QSettings::IniFormat);
    channels.beginGroup(u"channels"_s);
    // Init expects a{ss}, not QVariantMap's a{sv}.
    using Options = QMap<QString, QString>;
    qDBusRegisterMetaType<Options>();
    const Options options{
        {u"system_channel"_s, channels.value(u"system_channel"_s, u"https://ota.waydro.id/system"_s).toString()},
        {u"vendor_channel"_s, channels.value(u"vendor_channel"_s, u"https://ota.waydro.id/vendor"_s).toString()},
        {u"system_type"_s, variant}
    };
    auto init = QDBusMessage::createMethodCall(service, path, interface, u"Init"_s);
    init << QVariant::fromValue(options);
    QDBusPendingCallWatcher request(bus.asyncCall(init, 120000));
    connect(&request, &QDBusPendingCallWatcher::finished, this, [this, &request] {
        if (request.isError())
            interrupted();
    });
    if (request.isFinished() && request.isError())
        return false;

    QTimer cancellation;
    connect(&cancellation, &QTimer::timeout, this, [&] {
        if (QThread::currentThread()->isInterruptionRequested()) {
            cancellation.stop();
            bus.call(QDBusMessage::createMethodCall(service, path, interface, u"Cancel"_s), QDBus::Block, 30000);
            interrupted();
        }
    });
    cancellation.start(100);
    return exec() == 0 && !QThread::currentThread()->isInterruptionRequested();
}
