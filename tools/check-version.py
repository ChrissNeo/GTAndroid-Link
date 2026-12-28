#!/usr/bin/env python3
"""Prints the version resource of a PE file, as "Key: value" lines.

Usage: check-version.py <file>

Checks that a built GTAndroidLink.asi really carries the VERSIONINFO from
src/version.rc: Palm reads a file's ProductVersion to tell an installed copy's
version, and Explorer shows the same, so a build without the resource is a
packaging regression. tools/make-dist.sh runs this and fails when the
ProductVersion does not match the version being packaged.
"""
import struct
import sys


def u16(data, off):
    return struct.unpack_from("<H", data, off)[0]


def u32(data, off):
    return struct.unpack_from("<I", data, off)[0]


def parse(pe_path):
    with open(pe_path, "rb") as f:
        data = f.read()
    if data[:2] != b"MZ":
        raise SystemExit(f"{pe_path}: not a PE")
    pe = u32(data, 0x3C)
    if data[pe:pe + 4] != b"PE\0\0":
        raise SystemExit(f"{pe_path}: bad PE signature")
    nsec = u16(data, pe + 6)
    opt_size = u16(data, pe + 20)
    sec0 = pe + 24 + opt_size

    def off_of_rva(rva):
        for i in range(nsec):
            s = sec0 + i * 40
            sva, vsize, sraw = u32(data, s + 12), u32(data, s + 8), u32(data, s + 20)
            if sva <= rva < sva + vsize:
                return sraw + (rva - sva)
        raise SystemExit(f"{pe_path}: rva {rva:#x} not mapped")

    rsrc = None
    for i in range(nsec):
        s = sec0 + i * 40
        if data[s:s + 8].rstrip(b"\0") == b".rsrc":
            rsrc = u32(data, s + 12)
            break
    if rsrc is None:
        raise SystemExit(f"{pe_path}: no .rsrc section (the version resource is missing)")

    def walk_dir(dir_off):
        named = u16(data, dir_off + 12)
        ids = u16(data, dir_off + 14)
        base = dir_off + 16 + named * 8
        for i in range(ids):
            entry = base + i * 8
            yield u32(data, entry), u32(data, entry + 4)

    root = off_of_rva(rsrc)
    found = False
    for type_id, t_off in walk_dir(root):
        if type_id != 16:  # RT_VERSION
            continue
        if not t_off & 0x80000000:
            continue
        for _name, l_off in walk_dir(root + (t_off & 0x7FFFFFFF)):
            if not l_off & 0x80000000:
                emit(data, root, l_off, off_of_rva)
                found = True
            else:
                for _lang, d_off in walk_dir(root + (l_off & 0x7FFFFFFF)):
                    emit(data, root, d_off, off_of_rva)
                    found = True
    if not found:
        raise SystemExit(f"{pe_path}: no VERSIONINFO in .rsrc")


def emit(data, root, d_off, off_of_rva):
    v = off_of_rva(u32(data, root + d_off))
    size = u32(data, root + d_off + 4)
    blob = data[v:v + size]

    def skip_key(p):  # a wide string and its null terminator; unpadded
        while u16(blob, p) != 0:
            p += 2
        return p + 2

    # VS_VERSIONINFO header: wLen, wValLen, wType, key, pad, fixed info, children.
    p = 6
    p = (skip_key(p) + 3) & ~3
    p += 52  # VS_FIXEDFILEINFO
    end = u16(blob, 0)
    while p < end:
        block_len = u16(blob, p)
        if block_len == 0:
            break
        block_start = p
        q = (skip_key(p + 6) + 3) & ~3
        k = p + 6
        key_end = k
        while u16(blob, key_end) != 0:
            key_end += 2
        key = blob[k:key_end].decode("utf-16-le", "replace")
        if key == "StringFileInfo":
            # Children are StringTables; each holds the String entries.
            while q < block_start + block_len:
                tbl_len = u16(blob, q)
                if tbl_len == 0:
                    break
                tbl_start = q
                r = (skip_key(q + 6) + 3) & ~3
                while r < tbl_start + tbl_len:
                    str_len = u16(blob, r)
                    if str_len == 0:
                        break
                    val_len = u16(blob, r + 2)
                    sk = r + 6
                    send = sk
                    while u16(blob, send) != 0:
                        send += 2
                    skey = blob[sk:send].decode("utf-16-le", "replace")
                    vstart = (send + 2 + 3) & ~3
                    val = blob[vstart:vstart + val_len * 2].decode("utf-16-le", "replace").rstrip("\0")
                    print(f"{skey}: {val}")
                    r += str_len
                    r = (r + 3) & ~3
                q = tbl_start + tbl_len
                q = (q + 3) & ~3
        p = block_start + block_len
        p = (p + 3) & ~3


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    parse(sys.argv[1])
