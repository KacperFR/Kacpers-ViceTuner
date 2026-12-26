#!/usr/bin/env python3
"""Fetch official Swordpdf/ps5-fgng v1.0.0 ELF, verify SHA256, and emit src/fgng_blobs.h.

Extracts the five prebuilt in-game binaries directly from the official GPL-3.0
v1.0.0 release (ps5-fg-ng-1.0.0.elf):
  - ng_core_img      (compiled FGNG core + MOTION + FSR 3.1 + POST + HDR + TEXT shaders)
  - ng_stub_bin      (sceAgcDcbSetFlip trampoline)
  - ng_regstub_bin   (sceVideoOutRegisterBuffers2 trampoline)
  - ng_applystub_bin (TAA2U/PSSR::Execute trampoline)
  - ng_padstub_bin   (scePadReadState Anti-Lag trampoline)

Zero game-version RVAs are baked into these blobs: all addresses are supplied
at runtime by Kacpers ViceTuner's build profile (supporting both 01.000-01.002
and 01.003.001).
"""
import hashlib
import os
import struct
import sys
import urllib.request

FGNG_URL = "https://github.com/Swordpdf/ps5-fgng/releases/download/v1.0.0/ps5-fg-ng-1.0.0.elf"
FGNG_SHA256 = "9b79acc5b03b15d8e711c2a06d507e2817a5af99eeb4b23b517629880c884156"

NG_CORE_MAGIC = 0x3145524F43474E35
PLACEHOLDERS = {
    "ng_stub_bin":      0x5A5A474E31465A5A,
    "ng_regstub_bin":   0x5A5A474E3247525A,
    "ng_applystub_bin": 0x5A5A474E3341505A,
    "ng_padstub_bin":   0x5A5A474E3344505A,
}
WANT_SYMS = ("ng_core_img", "ng_stub_bin", "ng_regstub_bin", "ng_applystub_bin", "ng_padstub_bin")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_elf(cache_path: str) -> bytes:
    if os.path.isfile(cache_path):
        with open(cache_path, "rb") as f:
            data = f.read()
        if sha256_bytes(data) == FGNG_SHA256:
            return data
        print(f"Cached {cache_path} SHA256 mismatch; re-downloading...", file=sys.stderr)
    os.makedirs(os.path.dirname(os.path.abspath(cache_path)), exist_ok=True)
    print(f"Downloading {FGNG_URL} ...", file=sys.stderr)
    req = urllib.request.Request(FGNG_URL, headers={"User-Agent": "Kacpers-ViceTuner-Build"})
    with urllib.request.urlopen(req, timeout=60) as resp:
        data = resp.read()
    got = sha256_bytes(data)
    if got != FGNG_SHA256:
        raise RuntimeError(f"SHA256 mismatch for ps5-fg-ng-1.0.0.elf: got {got}, want {FGNG_SHA256}")
    tmp = cache_path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(data)
    os.replace(tmp, cache_path)
    return data


def extract_symbols(elf: bytes) -> dict:
    if elf[:4] != b"\x7fELF" or elf[4] != 2 or elf[5] != 1:
        raise RuntimeError("Not a 64-bit little-endian ELF")
    e_shoff = struct.unpack_from("<Q", elf, 40)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", elf, 58)
    secs = [
        struct.unpack_from("<IIQQQQIIQQ", elf, e_shoff + i * e_shentsize)
        for i in range(e_shnum)
    ]

    def cstr(offset: int) -> str:
        end = elf.index(0, offset)
        return elf[offset:end].decode("utf-8", "replace")

    out = {}
    for s in secs:
        if s[1] != 2:  # SHT_SYMTAB
            continue
        str_off = secs[s[6]][4]
        for j in range(0, s[5], s[9]):
            st_name, _info, _other, st_shndx, st_value, st_size = struct.unpack_from(
                "<IBBHQQ", elf, s[4] + j
            )
            name = cstr(str_off + st_name)
            if name in WANT_SYMS and st_size > 0:
                sec = secs[st_shndx]
                foff = sec[4] + (st_value - sec[3])
                out[name] = elf[foff : foff + st_size]
    missing = [k for k in WANT_SYMS if k not in out]
    if missing:
        raise RuntimeError(f"Missing expected FGNG symbols: {missing}")

    # Validate ng_core_img header
    core = out["ng_core_img"]
    magic, entry_off, img_bytes, mem_bytes = struct.unpack_from("<QQQQ", core, 0)
    if magic != NG_CORE_MAGIC or img_bytes != len(core) or entry_off >= img_bytes or mem_bytes < img_bytes:
        raise RuntimeError(
            f"Invalid ng_core_img header: magic=0x{magic:016x} img={img_bytes}/{len(core)} mem={mem_bytes}"
        )

    # Validate each stub contains its exact placeholder once
    for name, ph in PLACEHOLDERS.items():
        ph_b = struct.pack("<Q", ph)
        cnt = out[name].count(ph_b)
        if cnt != 1:
            raise RuntimeError(f"Stub {name} expected 1 placeholder 0x{ph:016x}, found {cnt}")
    return out


def emit_header(blobs: dict, out_path: str) -> None:
    tmp = out_path + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("/* Auto-generated from Swordpdf/ps5-fgng v1.0.0 (GPL-3.0-or-later).\n")
        f.write(f" * Source SHA256: {FGNG_SHA256}\n")
        f.write(" * Contains prebuilt FGNG v1.0.0 core (MOTION + FSR 3.1) and PIC stubs. */\n")
        f.write("#ifndef FGNG_BLOBS_H\n")
        f.write("#define FGNG_BLOBS_H\n\n")
        f.write("#include <stdint.h>\n\n")
        for name in WANT_SYMS:
            data = blobs[name]
            f.write(f"static const uint8_t FGNG_{name.upper()}[] = {{\n")
            for i in range(0, len(data), 16):
                chunk = data[i : i + 16]
                f.write("    " + ",".join(f"0x{b:02x}" for b in chunk) + ",\n")
            f.write("};\n")
            f.write(f"static const uint32_t FGNG_{name.upper()}_LEN = {len(data)}u;\n\n")
        f.write("#endif /* FGNG_BLOBS_H */\n")
    os.replace(tmp, out_path)


def main() -> int:
    out_path = sys.argv[1] if len(sys.argv) > 1 else "fgng_blobs.h"
    cache_path = sys.argv[2] if len(sys.argv) > 2 else os.environ.get(
        "FGNG_ELF_CACHE", os.path.join(os.path.dirname(os.path.abspath(out_path)), ".cache", "ps5-fg-ng-1.0.0.elf")
    )
    elf = load_elf(cache_path)
    blobs = extract_symbols(elf)
    emit_header(blobs, out_path)
    summary = ", ".join(f"{k}={len(blobs[k])}B" for k in WANT_SYMS)
    print(f"Generated {out_path} ({summary})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
