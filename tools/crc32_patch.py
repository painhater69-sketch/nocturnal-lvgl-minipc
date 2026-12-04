#!/usr/bin/env python3
"""
crc32_patch.py — Вычисление и запись CRC32 для bisrv.asd (SF2000 / GB300)
Использование: python3 tools/crc32_patch.py path/to/bisrv.asd
"""
import sys
import zlib
import struct

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 crc32_patch.py <bisrv.asd>")
        sys.exit(1)
    path = sys.argv[1]
    data = bytearray(open(path, "rb").read())
    if len(data) < 0x1000:
        raise ValueError("File too small to be bisrv.asd")
    # Стандартный CRC32 по телу файла (без последних 4 байт, если они уже зарезервированы)
    crc = zlib.crc32(data[:-4]) & 0xFFFFFFFF
    struct.pack_into("<I", data, len(data) - 4, crc)
    with open(path, "wb") as f:
        f.write(data)
    print(f"Patched {path}: CRC32 = 0x{crc:08X} ({len(data)} bytes)")

if __name__ == "__main__":
    main()
