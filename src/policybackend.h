// SPDX-License-Identifier: BSD-3-Clause
// Copyright 2024-2026 Nitrux Latinoamericana S.C.

#pragma once

#include <QString>
#include <QThread>
#include <functional>

class ApkWorker final : public QThread
{
    Q_OBJECT
    Q_PROPERTY(QString selectedImage MEMBER selectedImage)
public:
    QString selectedImage;
    std::function<void()> install;
    Q_INVOKABLE void cancel() { requestInterruption(); }

    Q_INVOKABLE void openWaydroid();

Q_SIGNALS:
    void installationVerified();

protected:
    void run() override { install(); }
};

int packagePolicy(const QString &cmd);
int intercept(const QString &path);
int launchWaydroid();
int systemUseCase();
int mockDialog(const QString &scenario);
