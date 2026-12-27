// SPDX-License-Identifier: BSD-3-Clause
#include "androidapk.h"

#include <QByteArrayView>
#include <QFile>
#include <QRegularExpression>
#include <QtEndian>
#include <archive.h>
#include <archive_entry.h>
#include <memory>

using namespace Qt::StringLiterals;

namespace
{
// Alpine also uses .apk. Only inspect the ZIP directory for detection.
bool manifest(const QFileInfo &file, QByteArray *data)
{
    if (!file.isFile())
        return false;
    std::unique_ptr<archive, decltype(&archive_read_free)> zip(archive_read_new(), archive_read_free);
    if (!zip || archive_read_support_format_zip_seekable(zip.get()) != ARCHIVE_OK
        || archive_read_open_filename(zip.get(), QFile::encodeName(file.absoluteFilePath()).constData(), 65536) != ARCHIVE_OK)
        return false;

    archive_entry *entry = nullptr;
    while (archive_read_next_header(zip.get(), &entry) == ARCHIVE_OK) {
        if (QByteArrayView(archive_entry_pathname(entry)) != "AndroidManifest.xml")
            continue;
        if (!data)
            return true;
        const auto size = archive_entry_size(entry);
        if (size < 8 || size > 4 * 1024 * 1024 || archive_entry_filetype(entry) != AE_IFREG)
            return false;
        data->resize(size);
        return archive_read_data(zip.get(), data->data(), size) == size;
    }
    return false;
}

quint16 word(QByteArrayView bytes, qsizetype at)
{
    return qFromLittleEndian<quint16>(bytes.data() + at);
}

quint32 number(QByteArrayView bytes, qsizetype at)
{
    return qFromLittleEndian<quint32>(bytes.data() + at);
}

// Android binary XML string pools use byte offsets and variable-length counts.
QString poolString(QByteArrayView pool, quint32 index)
{
    if (pool.size() < 28)
        return {};
    const qsizetype header = word(pool, 2);
    const qsizetype count = number(pool, 8);
    const qsizetype strings = number(pool, 20);
    if (header < 28 || index >= count || strings > pool.size() || count > (strings - header) / 4 || strings < header)
        return {};
    qsizetype pos = strings + number(pool, header + 4 * qsizetype(index));
    if (pos + 2 > pool.size())
        return {};
    if (number(pool, 16) & 0x100) {
        // UTF-8 strings store the UTF-16 length followed by the byte length.
        pos += (pool[pos] & 0x80) ? 2 : 1;
        if (pos >= pool.size())
            return {};
        qsizetype length = quint8(pool[pos++]);
        if (length & 0x80) {
            if (pos >= pool.size())
                return {};
            length = ((length & 0x7f) << 8) | quint8(pool[pos++]);
        }
        if (pos + length >= pool.size() || pool[pos + length] != 0)
            return {};
        return QString::fromUtf8(pool.data() + pos, length);
    }
    qsizetype length = word(pool, pos);
    pos += 2;
    if (length & 0x8000) {
        if (pos + 2 > pool.size())
            return {};
        length = ((length & 0x7fff) << 16) | word(pool, pos);
        pos += 2;
    }
    if (length > (pool.size() - pos) / 2)
        return {};
    QString value(length, Qt::Uninitialized);
    qFromLittleEndian<quint16>(pool.data() + pos, length, value.data());
    return value;
}

QString packageId(QByteArrayView xml)
{
    if (xml.size() < 8 || word(xml, 0) != 3)
        return {};
    qsizetype offset = word(xml, 2);
    const qsizetype size = number(xml, 4);
    if (offset < 8 || size > xml.size())
        return {};

    QByteArrayView pool;
    while (offset + 8 <= size) {
        const auto type = word(xml, offset);
        const qsizetype header = word(xml, offset + 2);
        const qsizetype length = number(xml, offset + 4);
        if (header < 8 || length < header || length > size - offset)
            return {};
        if (type == 1)
            pool = xml.sliced(offset, length);
        if (type == 0x102) {
            const auto node = xml.sliced(offset + header, length - header);
            if (node.size() < 20 || poolString(pool, number(node, 4)) != u"manifest")
                return {};
            const qsizetype first = word(node, 8);
            const qsizetype stride = word(node, 10);
            const qsizetype total = word(node, 12);
            if (first < 20 || stride < 20 || first + stride * total > node.size())
                return {};
            for (qsizetype i = 0; i < total; ++i) {
                const auto attr = node.sliced(first + i * stride, stride);
                if (number(attr, 0) == 0xffffffff && attr[15] == 3 && poolString(pool, number(attr, 4)) == u"package") {
                    const QString package = poolString(pool, number(attr, 16));
                    static const QRegularExpression valid(u"^[A-Za-z0-9_.]+\\z"_s);
                    return valid.match(package).hasMatch() ? package : QString();
                }
            }
            return {};
        }
        offset += length;
    }
    return {};
}
}

bool isAndroidApk(const QFileInfo &file)
{
    return manifest(file, nullptr);
}

QString androidPackage(const QFileInfo &file)
{
    QByteArray data;
    return manifest(file, &data) ? packageId(data) : QString();
}
