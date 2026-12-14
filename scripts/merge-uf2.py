#!/usr/bin/env python3
"""Merge the dual mode boot stub and the two left-half images into one UF2.

Usage: merge-uf2.py OUT.uf2 STUB.bin SLOT_P.uf2 SLOT_C.uf2

Concatenating UF2 files is not safe here: the Adafruit bootloader may reset after the
first file's numBlocks. So the payloads are re-encoded as one UF2 with one numbering.
Addresses come from dual/layout.h and are checked against each input image.
"""
import re
import struct
import sys
from pathlib import Path

MAGIC0, MAGIC1, MAGIC_END = 0x0A324655, 0x9E5D5157, 0x0AB16F30
FLAG_FAMILY = 0x00002000
NRF52840 = 0xADA52840
PAYLOAD = 256


def layout():
    text = (Path(__file__).resolve().parent.parent / "dual" / "layout.h").read_text()
    return {k: int(v, 16) for k, v in re.findall(r"#define (ZEN_DUAL_\w+) (0x[0-9a-fA-F]+)", text)}


def read_uf2(path):
    """Return {addr: bytes} of a UF2 file's payload blocks."""
    data = Path(path).read_bytes()
    out = {}
    for i in range(0, len(data), 512):
        m0, m1, flags, addr, size, _, _, family = struct.unpack_from("<8I", data, i)
        if (m0, m1) != (MAGIC0, MAGIC1):
            sys.exit(f"{path}: bad UF2 block at {i}")
        if flags & FLAG_FAMILY and family != NRF52840:
            sys.exit(f"{path}: family 0x{family:08x} is not nRF52840")
        out[addr] = data[i + 32 : i + 32 + size]
    return out


def check_span(name, blocks, start, size):
    lo, hi = min(blocks), max(a + len(b) for a, b in blocks.items())
    if lo != start or hi > start + size:
        sys.exit(f"{name}: spans 0x{lo:x}-0x{hi:x}, slot is 0x{start:x}-0x{start + size:x}")
    print(f"{name}: 0x{lo:x}-0x{hi:x} ({(hi - lo) // 1024} KB of {size // 1024} KB)")


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    out, stub, slot_p, slot_c = sys.argv[1:]
    L = layout()

    blocks = {}
    stub_bin = Path(stub).read_bytes()
    if len(stub_bin) > L["ZEN_DUAL_SLOT_P"] - L["ZEN_DUAL_STUB_ADDR"]:
        sys.exit("stub too large")
    for off in range(0, len(stub_bin), PAYLOAD):
        blocks[L["ZEN_DUAL_STUB_ADDR"] + off] = stub_bin[off : off + PAYLOAD]
    print(f"stub: {len(stub_bin)} bytes at 0x{L['ZEN_DUAL_STUB_ADDR']:x}")

    for name, path, start, size in (
        ("slot P", slot_p, L["ZEN_DUAL_SLOT_P"], L["ZEN_DUAL_SLOT_P_SIZE"]),
        ("slot C", slot_c, L["ZEN_DUAL_SLOT_C"], L["ZEN_DUAL_SLOT_C_SIZE"]),
    ):
        image = read_uf2(path)
        check_span(name, image, start, size)
        blocks.update(image)

    addrs = sorted(blocks)
    with open(out, "wb") as f:
        for n, addr in enumerate(addrs):
            payload = blocks[addr].ljust(PAYLOAD, b"\xff")
            header = struct.pack(
                "<8I", MAGIC0, MAGIC1, FLAG_FAMILY, addr, PAYLOAD, n, len(addrs), NRF52840
            )
            f.write(header + payload.ljust(476, b"\x00") + struct.pack("<I", MAGIC_END))
    print(f"{out}: {len(addrs)} blocks")


if __name__ == "__main__":
    main()
