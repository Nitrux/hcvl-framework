// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QDBusConnection>
#include <QEventLoop>

class WaydroidInitializer final : public QEventLoop
{
    Q_OBJECT
public:
    bool initialize(const QString &variant, QDBusConnection bus = QDBusConnection::systemBus());

private Q_SLOTS:
    void finished() { exit(0); }
    void interrupted() { exit(1); }
};
