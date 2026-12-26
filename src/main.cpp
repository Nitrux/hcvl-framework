// SPDX-License-Identifier: BSD-3-Clause
// Copyright 2024-2026 Nitrux Latinoamericana S.C.

#include "policybackend.h"

#include <KLocalizedString>

#include <QFile>
#include <QFileInfo>
#include <QSurfaceFormat>
#include <QTextStream>

using namespace Qt::StringLiterals;

int main(int argc, char **argv)
{
    KLocalizedString::setApplicationDomain("hcvl");
    QSurfaceFormat format;
    format.setAlphaBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);

    const QString cmd = QFileInfo(QFile::decodeName(argv[0])).fileName();
    if (cmd != u"hcvl"_s)
        return packagePolicy(cmd);

    const QString action = argc > 1 ? QFile::decodeName(argv[1]) : QString();
    if (action == u"--mock"_s && (argc == 2 || argc == 3))
        return mockDialog(argc == 3 ? QFile::decodeName(argv[2]) : u"appimage"_s);
    if (action == u"--waydroid"_s && argc == 2)
        return launchWaydroid();
    if (action == u"-v"_s && argc == 2)
        return systemUseCase();
    if (action == u"-f"_s && argc == 3)
        return intercept(QFile::decodeName(argv[2]));

    QTextStream(stderr) << i18n("Usage: hcvl --waydroid\n       hcvl -v\n       hcvl -f <filename>\n       hcvl --mock [appimage|legacy|package|vm|hardware|waydroid]") << '\n';
    return 1;
}
