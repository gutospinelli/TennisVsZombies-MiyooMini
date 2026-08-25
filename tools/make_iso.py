#!/usr/bin/env python3
"""
Tennis Vs Zombies - PS1 Disc & ISO9660 Generator
Builds SYSTEM.CNF, PSX.EXE, ISO9660 Data Track (Track 01), CD-DA Audio Tracks (Track 02-05), and CUE Sheet.
"""

import os
import sys
import struct
import wave
import shutil

SECTOR_SIZE_RAW = 2352
SECTOR_SIZE_DATA = 2048

def create_ps_exe(code_bytes, load_addr=0x80010000, initial_sp=0x801FFFF0):
    """
    Creates a valid PS-EXE header (2048 bytes) followed by code/data.
    """
    header = bytearray(2048)
    header[0:8] = b"PS-X EXE"
    struct.pack_into("<I", header, 0x10, load_addr)      # Initial PC
    struct.pack_into("<I", header, 0x18, load_addr)      # Text load address
    struct.pack_into("<I", header, 0x1C, len(code_bytes))# Text size
    struct.pack_into("<I", header, 0x30, initial_sp)     # Initial SP
    
    # North American license string
    lic_str = b"Sony Computer Entertainment Inc. for North America"
    header[0x4C:0x4C+len(lic_str)] = lic_str
    
    return bytes(header) + code_bytes

def create_iso9660_data_track(files_dict, volume_label="TENNIS_VS_ZOMBIES"):
    """
    Builds a Mode 2 Form 1 / Mode 1 2048-bytes/sector ISO9660 filesystem image.
    files_dict: dict of {"FILENAME.EXT;1": file_bytes}
    """
    # Layout:
    # Sectors 0-15: System area (0x00)
    # Sector 16: Primary Volume Descriptor (PVD)
    # Sector 17: Volume Descriptor Set Terminator
    # Sector 18: Path Table (L-Table)
    # Sector 19: Path Table (M-Table)
    # Sector 20: Root Directory Record
    # Sector 21+: File Data

    pvd_sector = 16
    root_dir_sector = 20
    next_free_sector = 21

    # Place files
    file_allocations = {}
    for fname, data in files_dict.items():
        size = len(data)
        num_sectors = (size + SECTOR_SIZE_DATA - 1) // SECTOR_SIZE_DATA
        file_allocations[fname] = (next_free_sector, size, data)
        next_free_sector += max(1, num_sectors)

    total_sectors = next_free_sector

    iso_data = bytearray(total_sectors * SECTOR_SIZE_DATA)

    # 1. Primary Volume Descriptor (Sector 16)
    pvd = bytearray(SECTOR_SIZE_DATA)
    pvd[0] = 0x01                                    # Type: PVD
    pvd[1:6] = b"CD001"                              # Standard ID
    pvd[6] = 0x01                                    # Version
    pvd[8:40] = b"PLAYSTATION".ljust(32)             # System ID
    pvd[40:72] = volume_label.encode('ascii').ljust(32) # Volume ID
    
    # Volume Space Size (Little & Big endian uint32)
    struct.pack_into("<I", pvd, 80, total_sectors)
    struct.pack_into(">I", pvd, 84, total_sectors)

    # Volume Set Size = 1
    struct.pack_into("<H", pvd, 120, 1)
    struct.pack_into(">H", pvd, 122, 1)
    # Volume Sequence Number = 1
    struct.pack_into("<H", pvd, 124, 1)
    struct.pack_into(">H", pvd, 126, 1)
    # Logical Block Size = 2048
    struct.pack_into("<H", pvd, 128, SECTOR_SIZE_DATA)
    struct.pack_into(">H", pvd, 130, SECTOR_SIZE_DATA)

    # Path Table Size = 10
    struct.pack_into("<I", pvd, 132, 10)
    struct.pack_into(">I", pvd, 136, 10)
    # Path Table Locations
    struct.pack_into("<I", pvd, 140, 18) # L-Path Table at sector 18
    struct.pack_into(">I", pvd, 148, 19) # M-Path Table at sector 19

    # Root Directory Record in PVD (34 bytes)
    root_rec = bytearray(34)
    root_rec[0] = 34                                  # Length of Directory Record
    root_rec[1] = 0                                   # Extended Attribute Record Length
    struct.pack_into("<I", root_rec, 2, root_dir_sector) # Location (LBA)
    struct.pack_into(">I", root_rec, 6, root_dir_sector)
    struct.pack_into("<I", root_rec, 10, SECTOR_SIZE_DATA) # Data Length
    struct.pack_into(">I", root_rec, 14, SECTOR_SIZE_DATA)
    root_rec[25] = 0x02                               # File Flags: Directory
    struct.pack_into("<H", root_rec, 28, 1)           # Volume Sequence Number
    struct.pack_into(">H", root_rec, 30, 1)
    root_rec[32] = 1                                  # Length of File Identifier
    root_rec[33] = 0x00                               # Root directory ID = 0x00
    pvd[156:156+34] = root_rec

    # Publisher, Preparer, Application
    pvd[318:446] = b"GUTO SPINELLI".ljust(128)
    pvd[446:574] = b"TENNIS VS ZOMBIES".ljust(128)
    pvd[574:702] = b"PLAYSTATION".ljust(128)

    iso_data[16 * SECTOR_SIZE_DATA : 17 * SECTOR_SIZE_DATA] = pvd

    # 2. Volume Descriptor Set Terminator (Sector 17)
    term = bytearray(SECTOR_SIZE_DATA)
    term[0] = 0xFF
    term[1:6] = b"CD001"
    term[6] = 0x01
    iso_data[17 * SECTOR_SIZE_DATA : 18 * SECTOR_SIZE_DATA] = term

    # 3. Path Tables (Sectors 18 and 19)
    # L-Table
    l_table = bytearray(SECTOR_SIZE_DATA)
    l_table[0] = 1 # Directory identifier length
    l_table[1] = 0 # Extended attribute
    struct.pack_into("<I", l_table, 2, root_dir_sector)
    struct.pack_into("<H", l_table, 6, 1) # Parent dir number
    l_table[8] = 0
    iso_data[18 * SECTOR_SIZE_DATA : 19 * SECTOR_SIZE_DATA] = l_table

    # M-Table
    m_table = bytearray(SECTOR_SIZE_DATA)
    m_table[0] = 1
    m_table[1] = 0
    struct.pack_into(">I", m_table, 2, root_dir_sector)
    struct.pack_into(">H", m_table, 6, 1)
    m_table[8] = 0
    iso_data[19 * SECTOR_SIZE_DATA : 20 * SECTOR_SIZE_DATA] = m_table

    # 4. Root Directory Sector (Sector 20)
    root_dir_data = bytearray(SECTOR_SIZE_DATA)
    offset = 0

    # "." Entry
    dot_rec = bytearray(34)
    dot_rec[0] = 34
    struct.pack_into("<I", dot_rec, 2, root_dir_sector)
    struct.pack_into(">I", dot_rec, 6, root_dir_sector)
    struct.pack_into("<I", dot_rec, 10, SECTOR_SIZE_DATA)
    struct.pack_into(">I", dot_rec, 14, SECTOR_SIZE_DATA)
    dot_rec[25] = 0x02
    struct.pack_into("<H", dot_rec, 28, 1)
    struct.pack_into(">H", dot_rec, 30, 1)
    dot_rec[32] = 1
    dot_rec[33] = 0x00
    root_dir_data[offset:offset+34] = dot_rec
    offset += 34

    # ".." Entry
    dotdot_rec = bytearray(34)
    dotdot_rec[0] = 34
    struct.pack_into("<I", dotdot_rec, 2, root_dir_sector)
    struct.pack_into(">I", dotdot_rec, 6, root_dir_sector)
    struct.pack_into("<I", dotdot_rec, 10, SECTOR_SIZE_DATA)
    struct.pack_into(">I", dotdot_rec, 14, SECTOR_SIZE_DATA)
    dotdot_rec[25] = 0x02
    struct.pack_into("<H", dotdot_rec, 28, 1)
    struct.pack_into(">H", dotdot_rec, 30, 1)
    dotdot_rec[32] = 1
    dotdot_rec[33] = 0x01
    root_dir_data[offset:offset+34] = dotdot_rec
    offset += 34

    # File Records
    for fname in sorted(file_allocations.keys()):
        lba, size, _ = file_allocations[fname]
        name_bytes = fname.encode('ascii')
        rec_len = 33 + len(name_bytes)
        if rec_len % 2 != 0:
            rec_len += 1 # Padding byte

        f_rec = bytearray(rec_len)
        f_rec[0] = rec_len
        struct.pack_into("<I", f_rec, 2, lba)
        struct.pack_into(">I", f_rec, 6, lba)
        struct.pack_into("<I", f_rec, 10, size)
        struct.pack_into(">I", f_rec, 14, size)
        f_rec[25] = 0x00 # Regular file
        struct.pack_into("<H", f_rec, 28, 1)
        struct.pack_into(">H", f_rec, 30, 1)
        f_rec[32] = len(name_bytes)
        f_rec[33:33+len(name_bytes)] = name_bytes

        root_dir_data[offset:offset+rec_len] = f_rec
        offset += rec_len

    iso_data[20 * SECTOR_SIZE_DATA : 21 * SECTOR_SIZE_DATA] = root_dir_data

    # 5. Write File Data
    for fname, (lba, size, data) in file_allocations.items():
        start_offset = lba * SECTOR_SIZE_DATA
        iso_data[start_offset : start_offset + size] = data

    return iso_data

def convert_2048_to_raw_2352(iso_2048_bytes):
    """
    Converts 2048-bytes/sector ISO data to standard 2352-bytes/sector Mode 2 Form 1 CD raw sectors.
    """
    num_sectors = len(iso_2048_bytes) // 2048
    raw_output = bytearray(num_sectors * 2352)

    # Sync header (12 bytes)
    sync = b"\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\x00"

    for s in range(num_sectors):
        # Calculate BCD MSF
        lba = s + 150 # 2 seconds lead-in
        m = (lba // 75) // 60
        sec = (lba // 75) % 60
        f = lba % 75

        bcd_m = ((m // 10) << 4) | (m % 10)
        bcd_s = ((sec // 10) << 4) | (sec % 10)
        bcd_f = ((f // 10) << 4) | (f % 10)

        sector_header = sync + struct.pack("BBBB", bcd_m, bcd_s, bcd_f, 0x02) # Mode 2
        # Sub-header (8 bytes)
        sub_header = b"\x00\x00\x08\x00\x00\x00\x08\x00"

        src_offset = s * 2048
        data_chunk = iso_2048_bytes[src_offset : src_offset + 2048]

        dst_offset = s * 2352
        raw_output[dst_offset : dst_offset + 16] = sector_header
        raw_output[dst_offset + 16 : dst_offset + 24] = sub_header
        raw_output[dst_offset + 24 : dst_offset + 2072] = data_chunk
        # Remaining 280 bytes: EDC / ECC (zeros acceptable in PCSX-ReARMed / emulator mode)

    return raw_output

def convert_wav_to_raw_audio_bin(wav_path):
    """
    Extracts raw 16-bit 44.1kHz stereo PCM data from WAV file and pads to multiple of 2352 bytes.
    """
    with wave.open(wav_path, 'rb') as wf:
        raw_pcm = wf.readframes(wf.getnframes())

    pad = (2352 - (len(raw_pcm) % 2352)) % 2352
    return raw_pcm + (b'\x00' * pad)

def main():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    assets_dir = os.path.join(base_dir, "assets")
    output_dir = os.path.join(base_dir, "output")
    os.makedirs(output_dir, exist_ok=True)

    print("=== Building PS1 Disc Image (CUE + Multi-Track BIN) ===")

    # 1. Prepare SYSTEM.CNF
    system_cnf = (
        "BOOT = cdrom:\\TVZ.EXE;1\r\n"
        "TCB = 4\r\n"
        "EVENT = 10\r\n"
        "STACK = 801FFFF0\r\n"
    ).encode('ascii')

    # 2. Build / Load TVZ.EXE
    tvz_exe_path = os.path.join(output_dir, "TVZ.EXE")
    if os.path.exists(tvz_exe_path):
        with open(tvz_exe_path, "rb") as f:
            tvz_exe = f.read()
    else:
        tvz_exe = create_ps_exe(b"\x00" * 4096)

    # 3. Assemble ISO9660 Filesystem
    files_to_pack = {
        "SYSTEM.CNF;1": system_cnf,
        "TVZ.EXE;1": tvz_exe,
    }

    # Add all TIM textures
    for fname in os.listdir(assets_dir):
        if fname.endswith(".tim") or fname.endswith(".vag"):
            fpath = os.path.join(assets_dir, fname)
            iso_fname = fname.upper().replace(".", "_") + ";1" if "." not in fname else fname.upper() + ";1"
            iso_fname = iso_fname.replace("-", "_")
            with open(fpath, "rb") as af:
                files_to_pack[iso_fname] = af.read()

    print(f"Packing {len(files_to_pack)} files into ISO9660 filesystem...")
    iso_2048 = create_iso9660_data_track(files_to_pack, volume_label="TENNIS_VS_ZOMBIES")
    track01_raw = convert_2048_to_raw_2352(iso_2048)

    track01_path = os.path.join(output_dir, "TennisVsZombies (Track 01).bin")
    with open(track01_path, "wb") as f:
        f.write(track01_raw)
    print(f"  -> Generated Track 01 Data: {track01_path} ({len(track01_raw)} bytes)")

    # 4. Generate CD-DA Audio Tracks (Tracks 02 to 05)
    audio_tracks = [
        ("Track02_Menu.wav", "TennisVsZombies (Track 02).bin", "Menu Soundtrack"),
        ("Track03_Regular.wav", "TennisVsZombies (Track 03).bin", "Regular Soundtrack"),
        ("Track04_Boss.wav", "TennisVsZombies (Track 04).bin", "Boss Soundtrack"),
        ("Track05_LastBoss.wav", "TennisVsZombies (Track 05).bin", "Last Boss Soundtrack"),
    ]

    for wav_name, bin_name, desc in audio_tracks:
        wav_path = os.path.join(assets_dir, wav_name)
        bin_path = os.path.join(output_dir, bin_name)
        if os.path.exists(wav_path):
            audio_raw = convert_wav_to_raw_audio_bin(wav_path)
            with open(bin_path, "wb") as f:
                f.write(audio_raw)
            print(f"  -> Generated {desc} ({bin_name}): {len(audio_raw)} bytes ({len(audio_raw)/1024/1024:.2f} MB)")
        else:
            print(f"Warning: {wav_path} not found!")

    # 5. Generate CUE Sheet
    cue_content = (
        'FILE "TennisVsZombies (Track 01).bin" BINARY\n'
        '  TRACK 01 MODE2/2352\n'
        '    INDEX 01 00:00:00\n'
        'FILE "TennisVsZombies (Track 02).bin" BINARY\n'
        '  TRACK 02 AUDIO\n'
        '    PREGAP 00:02:00\n'
        '    INDEX 01 00:00:00\n'
        'FILE "TennisVsZombies (Track 03).bin" BINARY\n'
        '  TRACK 03 AUDIO\n'
        '    INDEX 01 00:00:00\n'
        'FILE "TennisVsZombies (Track 04).bin" BINARY\n'
        '  TRACK 04 AUDIO\n'
        '    INDEX 01 00:00:00\n'
        'FILE "TennisVsZombies (Track 05).bin" BINARY\n'
        '  TRACK 05 AUDIO\n'
        '    INDEX 01 00:00:00\n'
    )

    cue_path = os.path.join(output_dir, "TennisVsZombies.cue")
    with open(cue_path, "w") as f:
        f.write(cue_content)
    print(f"\nGenerated CUE Sheet: {cue_path}")
    print("\n=== PS1 ROM BUILD COMPLETE ===")

if __name__ == "__main__":
    main()
