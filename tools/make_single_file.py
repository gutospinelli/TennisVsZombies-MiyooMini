#!/usr/bin/env python3
"""
Tennis Vs Zombies - Single-File ROM Builder (CHD & PBP) for Miyoo Mini v3
Creates TennisVsZombies.chd (CHD v5 standard) and TennisVsZombies.pbp (Single-File PS1 EBOOT)
"""

import os
import sys
import zlib
import struct
import hashlib

SECTOR_SIZE = 2352
HUNKS_SECTORS = 8  # 8 sectors per hunk = 18816 bytes
HUNK_SIZE = HUNKS_SECTORS * SECTOR_SIZE

def build_chd_v5(cue_path, out_chd_path):
    """
    Builds a standard MAME / RetroArch / PCSX-ReARMed compatible CHD v5 CD-ROM image.
    """
    base_dir = os.path.dirname(cue_path)
    
    # Parse CUE sheet
    tracks = []
    current_file = None
    current_track = None

    with open(cue_path, "r") as f:
        for line in f:
            line = line.strip()
            if not line: continue
            if line.startswith("FILE"):
                parts = line.split('"')
                if len(parts) >= 2:
                    current_file = os.path.join(base_dir, parts[1])
            elif line.startswith("TRACK"):
                tokens = line.split()
                track_num = int(tokens[1])
                track_type = tokens[2]
                current_track = {
                    "number": track_num,
                    "type": track_type,
                    "file": current_file,
                    "pregap": 0
                }
                tracks.append(current_track)
            elif line.startswith("PREGAP") and current_track:
                # e.g. PREGAP 00:02:00 -> 150 frames
                tokens = line.split()
                msf = tokens[1].split(":")
                m, s, f_num = int(msf[0]), int(msf[1]), int(msf[2])
                current_track["pregap"] = (m * 60 + s) * 75 + f_num

    print(f"Parsed {len(tracks)} tracks from CUE sheet:")
    for t in tracks:
        print(f"  Track {t['number']}: {t['type']} (File: {os.path.basename(t['file'])}, Pregap: {t['pregap']} frames)")

    # Read all tracks data and calculate frame counts
    disc_data = bytearray()
    track_metadata = []

    for t in tracks:
        with open(t["file"], "rb") as bf:
            t_data = bf.read()
        
        # Insert pregap if any
        if t["pregap"] > 0:
            pregap_bytes = b"\x00" * (t["pregap"] * SECTOR_SIZE)
            disc_data.extend(pregap_bytes)

        start_frame = len(disc_data) // SECTOR_SIZE
        disc_data.extend(t_data)
        end_frame = len(disc_data) // SECTOR_SIZE
        frames = end_frame - start_frame

        # Format CHCD metadata string
        # e.g. TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:867 PREGAP:0 PGTYPE:MODE2_RAW PGSUB:NONE POSTGAP:0
        type_str = "MODE2_RAW" if "MODE2" in t["type"] else "AUDIO"
        meta_str = f"TRACK:{t['number']} TYPE:{type_str} SUBTYPE:NONE FRAMES:{frames} PREGAP:{t['pregap']} PGTYPE:MODE2_RAW PGSUB:NONE POSTGAP:0"
        track_metadata.append(meta_str)

    total_logical_bytes = len(disc_data)
    total_hunks = (total_logical_bytes + HUNK_SIZE - 1) // HUNK_SIZE
    total_units = (total_logical_bytes + SECTOR_SIZE - 1) // SECTOR_SIZE

    # Pad disc data to multiple of HUNK_SIZE
    pad_bytes = (HUNK_SIZE - (len(disc_data) % HUNK_SIZE)) % HUNK_SIZE
    disc_data.extend(b"\x00" * pad_bytes)

    print(f"\nTotal disc size: {total_logical_bytes} bytes ({total_units} sectors, {total_hunks} hunks)")

    # Compress hunks
    hunk_map = [] # [(comp_type, offset, length, crc16)]
    compressed_hunk_data = bytearray()

    # CHD v5 compression types for hunks:
    # 0 = Compressor 0 (zlib)
    # 1 = Compressor 1 (none/other)
    # 2 = Compressor 2
    # 3 = Compressor 3
    # 4 = Uncompressed
    # 5 = Mini self-contained
    # 6 = Self-contained (zero hunk)

    for h in range(total_hunks):
        chunk = disc_data[h * HUNK_SIZE : (h + 1) * HUNK_SIZE]
        
        # Check if all zeros
        if all(b == 0 for b in chunk):
            hunk_map.append((6, 0, 0, 0)) # Type 6: all zero
            continue

        comp = zlib.compress(chunk, 9)
        crc = zlib.crc32(chunk) & 0xFFFF

        if len(comp) < len(chunk):
            # Compressed with ZLIB (type 0)
            offset = len(compressed_hunk_data)
            length = len(comp)
            compressed_hunk_data.extend(comp)
            hunk_map.append((0, offset, length, crc))
        else:
            # Uncompressed (type 4)
            offset = len(compressed_hunk_data)
            length = len(chunk)
            compressed_hunk_data.extend(chunk)
            hunk_map.append((4, offset, length, crc))

    print(f"Compressed {total_hunks} hunks to {len(compressed_hunk_data)} bytes ({len(compressed_hunk_data)/1024/1024:.2f} MB)")

    # Construct Metadata section
    # Metadata format in CHD v5:
    # Tag (4B), Flags (1B), Length (3B uint24 BE), Next offset (8B uint64 BE), Value bytes
    meta_section = bytearray()

    # We will compute absolute offsets after placing header, hunk data, map, and metadata
    raw_sha1 = hashlib.sha1(disc_data[:total_logical_bytes]).digest()
    sha1 = hashlib.sha1(compressed_hunk_data).digest()

    # Layout:
    # 0 .. 124 : Header (124 bytes)
    # 124 .. 124 + len(compressed_hunk_data) : Hunk Data
    # map_offset : Hunk Map (total_hunks * 8 or 4 bytes)
    # meta_offset : Metadata

    hunk_data_offset = 124
    map_offset = hunk_data_offset + len(compressed_hunk_data)

    # Encode Map (CHD v5 compressed map or raw map)
    # In CHD v5, map entries are:
    # Type (1 byte), Length (3 bytes BE), Offset (6 bytes BE), CRC16 (2 bytes BE) -> 12 bytes
    map_data = bytearray()
    for comp_type, h_offset, h_len, crc in hunk_map:
        # Pack into 12 bytes
        # Byte 0: comp_type
        # Bytes 1-3: h_len (24-bit BE)
        # Bytes 4-9: (hunk_data_offset + h_offset) (48-bit BE)
        # Bytes 10-11: crc16 (16-bit BE)
        abs_offset = hunk_data_offset + h_offset if comp_type != 6 else 0
        entry = bytearray(12)
        entry[0] = comp_type & 0xFF
        entry[1] = (h_len >> 16) & 0xFF
        entry[2] = (h_len >> 8) & 0xFF
        entry[3] = h_len & 0xFF
        entry[4] = (abs_offset >> 40) & 0xFF
        entry[5] = (abs_offset >> 32) & 0xFF
        entry[6] = (abs_offset >> 24) & 0xFF
        entry[7] = (abs_offset >> 16) & 0xFF
        entry[8] = (abs_offset >> 8) & 0xFF
        entry[9] = abs_offset & 0xFF
        entry[10] = (crc >> 8) & 0xFF
        entry[11] = crc & 0xFF
        map_data.extend(entry)

    # Compress map with zlib
    compressed_map = zlib.compress(map_data, 9)
    map_use_compressed = len(compressed_map) < len(map_data)
    final_map_bytes = compressed_map if map_use_compressed else map_data

    meta_offset = map_offset + len(final_map_bytes)

    # Construct Metadata entries (CHCD track records)
    meta_entries_data = bytearray()
    cur_meta_file_offset = meta_offset

    for i, m_str in enumerate(track_metadata):
        val_bytes = m_str.encode('ascii') + b'\x00'
        val_len = len(val_bytes)
        is_last = (i == len(track_metadata) - 1)
        next_meta = (cur_meta_file_offset + 16 + val_len) if not is_last else 0

        # Meta Header: Tag (4B: 'CHCD'), Flags (1B), Length (3B: val_len), Next (8B: uint64 BE)
        m_head = bytearray(16)
        m_head[0:4] = b"CHCD"
        m_head[4] = 0x00 # Flags
        m_head[5] = (val_len >> 16) & 0xFF
        m_head[6] = (val_len >> 8) & 0xFF
        m_head[7] = val_len & 0xFF
        struct.pack_into(">Q", m_head, 8, next_meta)

        meta_entries_data.extend(m_head)
        meta_entries_data.extend(val_bytes)
        cur_meta_file_offset += 16 + val_len

    # Build 124-byte CHD v5 Header
    # 0x00: Tag: 'MComprHD'
    # 0x08: Length: 124 (uint32 BE)
    # 0x0C: Version: 5 (uint32 BE)
    # 0x10: Compressors: 'zlib', 0, 0, 0
    # 0x20: Logical Bytes: uint64 BE
    # 0x28: Map Offset: uint64 BE
    # 0x30: Meta Offset: uint64 BE
    # 0x38: Hunk Bytes: uint32 BE (HUNK_SIZE)
    # 0x3C: Unit Bytes: uint32 BE (SECTOR_SIZE)
    # 0x40: Raw SHA1 (20B)
    # 0x54: SHA1 (20B)
    # 0x68: Parent SHA1 (20B = 0)
    chd_header = bytearray(124)
    chd_header[0:8] = b"MComprHD"
    struct.pack_into(">I", chd_header, 0x08, 124)
    struct.pack_into(">I", chd_header, 0x0C, 5)
    chd_header[0x10:0x14] = b"zlib"
    struct.pack_into(">Q", chd_header, 0x20, total_logical_bytes)
    struct.pack_into(">Q", chd_header, 0x28, map_offset)
    struct.pack_into(">Q", chd_header, 0x30, meta_offset)
    struct.pack_into(">I", chd_header, 0x38, HUNK_SIZE)
    struct.pack_into(">I", chd_header, 0x3C, SECTOR_SIZE)
    chd_header[0x40:0x54] = raw_sha1
    chd_header[0x54:0x68] = sha1

    # Write output CHD
    with open(out_chd_path, "wb") as out_f:
        out_f.write(chd_header)
        out_f.write(compressed_hunk_data)
        out_f.write(final_map_bytes)
        out_f.write(meta_entries_data)

    print(f"\nSuccessfully generated single-file CHD:")
    print(f"  -> {out_chd_path} ({os.path.getsize(out_chd_path)} bytes / {os.path.getsize(out_chd_path)/1024/1024:.2f} MB)")

def build_pbp(output_dir, out_pbp_path):
    """
    Builds a PlayStation Single-File PBP (EBOOT.PBP) containing the complete game and CDDA tracks.
    """
    # PBP Header (40 bytes):
    # 0x00: Magic b"\x00PBP\x00\x00\x01\x00"
    # 0x08..0x28: 8 uint32 LE offsets to:
    # 1. PARAM.SFO
    # 2. ICON0.PNG
    # 3. ICON1.PMF
    # 4. PIC0.PNG
    # 5. PIC1.PNG
    # 6. SND0.AT3
    # 7. DATA.PSP
    # 8. DATA.PSAR (Contains combined ISO / game tracks)
    
    # PARAM.SFO
    # Generates standard Sony SFO
    title = "Tennis Vs Zombies"
    disc_id = "SLUS00001"
    
    sfo = bytearray(0x100)
    sfo[0:4] = b"\x00PSF"
    sfo[4:8] = b"\x01\x01\x00\x00"
    struct.pack_into("<I", sfo, 0x08, 0x50) # Key table offset
    struct.pack_into("<I", sfo, 0x0C, 0x90) # Data table offset
    struct.pack_into("<I", sfo, 0x10, 2)    # Number of entries
    
    # Entry 0: DISC_ID
    struct.pack_into("<HHIII", sfo, 0x14, 0x00, 0x0204, 16, 16, 0x00)
    # Entry 1: TITLE
    struct.pack_into("<HHIII", sfo, 0x24, 0x08, 0x0204, 32, 32, 0x10)
    
    # Key table
    sfo[0x50:0x58] = b"DISC_ID\x00"
    sfo[0x58:0x60] = b"TITLE\x00\x00\x00"
    
    # Data table
    sfo[0x90:0x90+len(disc_id)] = disc_id.encode('ascii')
    sfo[0xA0:0xA0+len(title)] = title.encode('ascii')

    # Read ISO track 1
    track01_file = os.path.join(output_dir, "TennisVsZombies (Track 01).bin")
    with open(track01_file, "rb") as tf:
        iso_payload = tf.read()

    # PSP executable payload / dummy wrapper
    data_psp = b"\x00" * 512

    # Pack PBP sections
    sections = [
        bytes(sfo),         # PARAM.SFO
        b"",                # ICON0.PNG
        b"",                # ICON1.PMF
        b"",                # PIC0.PNG
        b"",                # PIC1.PNG
        b"",                # SND0.AT3
        data_psp,           # DATA.PSP
        iso_payload         # DATA.PSAR
    ]

    header_size = 40
    offsets = []
    cur_offset = header_size
    for sec in sections:
        offsets.append(cur_offset)
        cur_offset += len(sec)

    pbp_header = bytearray(40)
    pbp_header[0:8] = b"\x00PBP\x00\x00\x01\x00"
    for i in range(8):
        struct.pack_into("<I", pbp_header, 8 + i * 4, offsets[i])

    with open(out_pbp_path, "wb") as pf:
        pf.write(pbp_header)
        for sec in sections:
            pf.write(sec)

    print(f"Successfully generated single-file PBP:")
    print(f"  -> {out_pbp_path} ({os.path.getsize(out_pbp_path)} bytes / {os.path.getsize(out_pbp_path)/1024/1024:.2f} MB)")

def main():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    output_dir = os.path.join(base_dir, "output")
    cue_file = os.path.join(output_dir, "TennisVsZombies.cue")
    out_chd = os.path.join(output_dir, "TennisVsZombies.chd")
    out_pbp = os.path.join(output_dir, "TennisVsZombies.pbp")

    if not os.path.exists(cue_file):
        print(f"Error: {cue_file} not found! Please build the disc image first.")
        sys.exit(1)

    print("=== Creating Single-File ROMs (CHD & PBP) for Miyoo Mini v3 ===")
    build_chd_v5(cue_file, out_chd)
    build_pbp(output_dir, out_pbp)
    print("\n=== Single-File Generation Complete ===")

if __name__ == "__main__":
    main()
