# SPDX-License-Identifier: BSD-3-Clause
"""Read the package attribute of Android's binary XML manifest for verification."""
import re
import struct
import sys
import zipfile


def package_id(data):
    kind, offset, size = struct.unpack_from("<HHI", data)
    if kind != 3 or offset < 8 or size > len(data):
        return None

    def string(index):
        if index >= count:
            raise ValueError
        pos = strings + struct.unpack_from("<I", pool, header + 4 * index)[0]
        if flags & 0x100:  # UTF-8 has both a character and a byte count.
            pos += 2 if pool[pos] & 0x80 else 1
            pos += 2 if pool[pos] & 0x80 else 1
            return pool[pos:pool.index(b"\0", pos)].decode()
        length = struct.unpack_from("<H", pool, pos)[0]
        pos += 2
        if length & 0x8000:
            length = ((length & 0x7fff) << 16) | struct.unpack_from("<H", pool, pos)[0]
            pos += 2
        return pool[pos:pos + length * 2].decode("utf-16-le")

    pool = None
    while offset + 8 <= size:
        kind, start, length = struct.unpack_from("<HHI", data, offset)
        if start < 8 or length < start or offset + length > size:
            return None
        if kind == 1:  # RES_STRING_POOL_TYPE
            pool = data[offset:offset + length]
            header = start
            count, _, flags, strings = struct.unpack_from("<IIII", pool, 8)
        elif kind == 0x102 and pool is not None:  # RES_XML_START_ELEMENT_TYPE
            node = data[offset + start:offset + length]
            name, first, stride, total = struct.unpack_from("<IHHH", node, 4)
            if string(name) != "manifest" or stride < 20 or first + total * stride > len(node):
                return None
            for index in range(total):
                attr = first + index * stride
                namespace, key, raw, value_type, value = struct.unpack_from("<III3xBI", node, attr)
                if namespace == 0xffffffff and string(key) == "package" and value_type == 3:
                    return string(value)
            return None
        offset += length


if __name__ == "__main__":
    with zipfile.ZipFile(sys.argv[1]) as apk:
        with apk.open("AndroidManifest.xml") as manifest:
            package = package_id(manifest.read(4 * 1024 * 1024))
            if package and re.fullmatch(r"[A-Za-z0-9_.]+", package):
                print(package)
