// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QFileInfo>

bool isAndroidApk(const QFileInfo &file);
QString androidPackage(const QFileInfo &file);
