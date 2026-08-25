#!/usr/bin/env python3
"""
Converts MIPS-I ELF executable into valid Sony PlayStation PS-EXE (TVZ.EXE)
"""

import sys
import struct
import os

def elf_to_psexe(elf_path, psexe_path):
    with open(elf_path, "rb") as f:
        elf_bytes = f.read()

    # ELF Header (32-bit LSB)
    if elf_bytes[:4] != b"\x7fELF":
        raise ValueError("Not an ELF file")

    e_entry = struct.unpack_from("<I", elf_bytes, 0x18)[0]
    e_phoff = struct.unpack_from("<I", elf_bytes, 0x1C)[0]
    e_phentsize = struct.unpack_from("<H", elf_bytes, 0x2A)[0]
    e_phnum = struct.unpack_from("<H", elf_bytes, 0x2C)[0]

    # Find loadable segments
    load_segments = []
    for i in range(e_phnum):
        ph_offset = e_phoff + i * e_phentsize
        p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align = struct.unpack_from("<IIIIIIII", elf_bytes, ph_offset)
        if p_type == 1: # PT_LOAD
            seg_data = elf_bytes[p_offset : p_offset + p_filesz]
            load_segments.append((p_vaddr, seg_data, p_memsz))

    if not load_segments:
        raise ValueError("No PT_LOAD segment found in ELF")

    # Base address and total payload
    min_vaddr = min(s[0] for s in load_segments)
    max_vaddr = max(s[0] + len(s[1]) for s in load_segments)
    total_len = max_vaddr - min_vaddr

    # Align total_len to multiple of 2048 bytes
    pad = (2048 - (total_len % 2048)) % 2048
    payload = bytearray(total_len + pad)

    for vaddr, data, _ in load_segments:
        offset = vaddr - min_vaddr
        payload[offset : offset + len(data)] = data

    # PS-EXE Header (2048 bytes)
    header = bytearray(2048)
    header[0:8] = b"PS-X EXE"
    struct.pack_into("<I", header, 0x10, e_entry)     # Initial PC (0x80010000)
    struct.pack_into("<I", header, 0x14, 0x00000000)  # Initial GP
    struct.pack_into("<I", header, 0x18, min_vaddr)   # Text load address (0x80010000)
    struct.pack_into("<I", header, 0x1C, len(payload))# Text size (multiple of 2048)
    struct.pack_into("<I", header, 0x30, 0x801FFF00)  # Initial SP
    struct.pack_into("<I", header, 0x34, 0x00000000)  # SP Offset

    lic = b"Sony Computer Entertainment Inc. for North America"
    header[0x4C:0x4C+len(lic)] = lic

    with open(psexe_path, "wb") as f:
        f.write(header)
        f.write(payload)

    print(f"Generated PS-EXE: {psexe_path} ({os.path.getsize(psexe_path)} bytes, Entry: 0x{e_entry:08X}, Load: 0x{min_vaddr:08X})")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: elf2psexe.py <input.elf> <output.exe>")
        sys.exit(1)
    elf_to_psexe(sys.argv[1], sys.argv[2])
