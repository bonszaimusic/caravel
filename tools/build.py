#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""Build Felucca: the app, the update loader and an installable .fwsc package.

  tools/build.py [--release VERSION | --binary-version VERSION]

Outputs in build/: felucca.bin (app), loader/ota.bin (update loader),
caravel.fwsc (package). A release build (--release X.Y) writes caravel-X.Y.fwsc and a folder
release-X.Y/ with the package, app, loader, complete recursive source, build record,
SHA256SUMS, sample attribution and all project notices/licence files. Release source must be clean.
--binary-version uses the same version/product/compiler flags, package name, strict SDK hashes
and output safety guard, but builds binaries only: no Git requirement, build record, source archive
or verified release folder. Use it to rebuild binaries from an extracted source archive.
See BUILDING.md for the toolchain and the SDK.

The JieLi toolchain is Linux x86-64 only. JIELI_TOOLCHAIN points at it; on
macOS (or with JIELI_DOCKER=1) each tool runs in a linux/amd64 container.
"""
import argparse
import hashlib
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
FW = SRC / "firmware"
OUT = SRC / "build"
GEN = OUT / "gen"
LDR = OUT / "loader"
sys.path.insert(0, str(SRC / "tools"))
import fm1pkg_make  # noqa: E402
import lz4blk  # noqa: E402
import release_artifacts  # noqa: E402

APP_XIP = 0x02000120                # app.bin offset 0 in the XIP map; the SPL jumps here
APP_SLOT = fm1pkg_make.APP_SLOT
LOADER_LOAD = 0x01C0A800
LOADER_NAME = b"usb_hid_ota.bin"    # the file name the SPL looks for
DOCKER_IMAGE = os.environ.get("JIELI_DOCKER_IMAGE", "debian:bookworm-slim")
CFLAGS = ["-Os", "-ffunction-sections", "-fno-builtin", "-Wall", "-Wno-unused-function"]
LINE = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t(.*)$")

# SDK files of AC79NN_SDK_V1.2.1_2023-12-13 (the tested version)
SDK_SHA256 = release_artifacts.SDK_SHA256

PRODUCT = "FM-1_900"                # package identity; versioned builds are FM-1_9XY
VERSION = None                      # versioned-build override (default: firmware/src/felucca.c)
# FELUCCA_CPU2 (firmware/src/felucca.c), unset or 1, the default (1.6.1): the second core is built in, its entry and
# stacks (firmware/hal/fm1_cpu1.S) linked and its waiting loop (.c1_text) checked; MENU > SYSTEM > 2ND CORE starts it
# (OFF by default: one core, as 1.6). FELUCCA_CPU2=0: none of it is built (1.6's one-core code and RAM)
# FORMAT 2 production profile: seven engines, complete HOME/PAIR project container.
# Setting CPU2=0
# omits the worker but retains HOME/PAIR/storage. Native legacy tests set their
# own compile-time options and remain independent from this target profile.
for _feature in ("FELUCCA_HOME_PERF", "FELUCCA_PAIR_MORPH", "FELUCCA_PERF_HW"):
    os.environ.setdefault(_feature, "1")
# CARAVEL_UX_CAPTURE belongs to the production profile: a plain build ships CAPTURE (CARAVEL_UX_CAPTURE=0 builds without it).
for _feature in ("CARAVEL_SLIM", "CARAVEL_FORMAT2", "CARAVEL_UX_LAYERS", "CARAVEL_UX_EVOLVE", "CARAVEL_ELASTIC_P1", "CARAVEL_ELASTIC_PLAYABLE", "CARAVEL_UX_CAPTURE"):
    os.environ.setdefault(_feature, "1")
os.environ.setdefault("CARAVEL_REVERB_MINIMAL", "1")
# 1.2.0: STASIS 2.0 (full-ring source, REGION, TEXTURE/TANK, DRY/HALL/FEED), the V7 scope and the PLAY-style BUILD FX pages
# belong to the production profile; any of them can still be switched off with =0 (the 1.1.1 comparison builds do).
for _feature in ("CARAVEL_STASIS_EXPAND", "CARAVEL_STASIS2", "CARAVEL_STASIS_SCOPE_V6", "CARAVEL_UX_BUILD_FX_PLAY_STYLE"):
    os.environ.setdefault(_feature, "1")
# Caravel 2.0 UI (owner 2026-12-05): the shared pages, FX V2, the track rails and the page sets belong to the production profile.
# SHIMMER is off in it (the owner's decision; its cost was ~470 % CPU); =0 on any of them builds the 1.2 UI for comparison.
for _feature in ("CARAVEL_UX_SHARED_PAGES", "CARAVEL_FX_ARCH_V2", "CARAVEL_SHIMMER_OFF", "CARAVEL_TRACK_RAILS"):
    os.environ.setdefault(_feature, "1")
os.environ.setdefault("FELUCCA_SLICE", "0")
CPU2 = os.environ.get("FELUCCA_CPU2") != "0"
os.environ.setdefault("CARAVEL_DUALCORE_D1", "1" if CPU2 else "0")


def toolchain():
    tc = os.environ.get("JIELI_TOOLCHAIN")
    if not tc or not (Path(tc) / "pi32v2" / "bin" / "clang").exists():
        raise SystemExit("JIELI_TOOLCHAIN must point at the JieLi Linux toolchain "
                         "(the directory with pi32v2/ and common/; see tools/get_toolchain.sh)")
    return Path(tc).resolve()


def use_docker():
    native = platform.system() == "Linux" and platform.machine() in ("x86_64", "AMD64")
    return os.environ.get("JIELI_DOCKER", "0" if native else "1") == "1"


def tc(tool, *args):
    """run a toolchain binary (pi32v2/bin/..., common/bin/...) with cwd SRC; paths relative to SRC"""
    rel = [str(Path(a).resolve().relative_to(SRC)) if isinstance(a, Path) else a for a in args]
    if tool == "cc":                # the toolchain's cc wrapper needs python3; call clang directly
        tool, rel = "pi32v2/bin/clang", ["-target", "pi32v2", *rel]
    if use_docker():
        cmd = ["docker", "run", "--rm", "--platform", "linux/amd64", "-v", f"{SRC}:/work",
               "-v", f"{toolchain()}:/opt/jieli:ro", "-w", "/work", DOCKER_IMAGE, f"/opt/jieli/{tool}", *rel]
    else:
        cmd = [str(toolchain() / tool), *rel]
    r = subprocess.run(cmd, cwd=SRC, capture_output=True, text=True)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit(f"build: {tool} failed")
    if r.stderr.strip():
        sys.stderr.write(r.stderr)
    return r.stdout


def tc_all(*cmds):
    with ThreadPoolExecutor(len(cmds)) as ex:
        return list(ex.map(lambda c: tc(*c), cmds))


def generate():
    """generated headers (UI fonts, icons, keycaps, palettes, tables, samples)"""
    GEN.mkdir(parents=True, exist_ok=True)
    for old in ("felucca_font.h", "felucca_icons.h"):     # headers of the bitmap font and icon atlas
        (GEN / old).unlink(missing_ok=True)
    tools = SRC / "tools"
    cmds = [[tools / "gen_aa_font.py", GEN / "ui_fonts.h", "--preset", "inter-tight"],
            [tools / "gen_aa_icons.py", GEN / "ui_icons.h"],
            [tools / "gen_aa_keycaps.py", GEN / "ui_keycaps.h"],
            [tools / "gen_ui_palettes.py", GEN / "ui_palettes.h"],
            [tools / "gen_tables.py", GEN / "felucca_tables.h"]]
    procs = [subprocess.Popen([sys.executable, *map(str, c)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              text=True) for c in cmds]
    failed = []
    for c, p in zip(cmds, procs):
        sys.stdout.write(p.communicate()[0])
        if p.returncode:
            failed.append(c[0].name)
    if failed:
        raise SystemExit(f"build: {', '.join(failed)} failed")


# ---- update loader

def crc16(d, c=0):
    for b in d:
        c ^= b << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else c << 1
        c &= 0xFFFF
    return c


def ldr_head(dcrc, a, b, attr, name):
    body = struct.pack("<HIIBBH16s", dcrc, a, b, attr, 0, 0, name)
    return struct.pack("<H", crc16(body)) + body


def ldr_wrap(image):
    """ota.bin = outer JLFS head (32 B) + inner head (32 B, load address) +
    blocks [clen u32][dlen u32][LZ4 block], dlen 4096 except the last"""
    blocks = bytearray()
    for i in range(0, len(image), 4096):
        raw = image[i:i + 4096]
        c = lz4blk.compress(raw)
        if len(c) > 4096 or lz4blk.decompress(c) != raw:
            raise SystemExit(f"loader: block {i // 4096} does not compress below 4096 B")
        blocks += struct.pack("<II", len(c), len(raw)) + c
    inner = ldr_head(crc16(image), len(image), LOADER_LOAD, 0, LOADER_NAME)
    body = inner + bytes(blocks)
    return ldr_head(crc16(body), 0x20, len(body), 0x41, LOADER_NAME) + body


def build_loader():
    LDR.mkdir(parents=True, exist_ok=True)
    src = FW / "loader"
    flags = [*CFLAGS, "-Ifirmware/hal", "-Ifirmware/src"]
    tc_all(("cc", "-c", src / "crt0_ldr.S", "-o", LDR / "crt0_ldr.o"),
           ("cc", *flags, "-c", src / "loader.c", "-o", LDR / "loader.o"))
    elf = LDR / "loader.elf"
    tc("pi32v2/bin/ld", "--gc-sections", "-e", "_start", "-T", src / "loader.ld",
       LDR / "crt0_ldr.o", LDR / "loader.o", "-o", elf)
    _, dis, hdr, syms = tc_all(("common/bin/objcopy", "-O", "binary", "-j", ".text", elf, LDR / "loader.bin"),
                               ("common/bin/objdump", "-d", elf),
                               ("common/bin/objdump", "-h", elf),
                               ("common/bin/objdump", "-t", elf))
    (LDR / "loader.dis").write_text(dis)
    for ln in hdr.splitlines():     # the loader rewrites the flash: nothing may run from XIP
        p = ln.split()
        if len(p) > 4 and p[1].startswith(".") and int(p[3], 16) >= 0x02000000 and int(p[2], 16):
            raise SystemExit(f"loader: section {p[1]} at {p[3]} is outside RAM")
    image = (LDR / "loader.bin").read_bytes()
    if not image or len(image) > 0x14000:
        raise SystemExit("loader: image empty or too big")
    ota = ldr_wrap(image)
    (LDR / "ota.bin").write_bytes(ota)
    bss = [int(ln.split()[0], 16) for ln in syms.splitlines() if ln.rstrip().endswith("_bss_end")]
    print(f"loader: image {len(image)} B at {LOADER_LOAD:#x}" + (f", bss end {bss[0]:#x}" if bss else ""))
    print(f"loader: ota.bin {len(ota)} B")
    return ota


# ---- app

def ld_regions():
    """firmware/app.ld's MEMORY regions: name -> (origin, length)"""
    regs = {}
    for m in re.finditer(r"^\s*(\w+)\s*\([rwx]+\)\s*:\s*ORIGIN\s*=\s*(\w+),\s*LENGTH\s*=\s*(\w+)",
                         (FW / "app.ld").read_text(), re.M):
        n = m.group(3)
        regs[m.group(1)] = (int(m.group(2), 0), int(n[:-1], 0) * 1024 if n.endswith("K") else int(n, 0))
    return regs


def build_app():
    flags = [*CFLAGS, "-Ifirmware/hal", "-Ifirmware/src", "-Ibuild/gen"]
    math_libraries = []
    if os.environ.get("CARAVEL_FX_ARCH_V2") == "1":
        # FX V2's pitch engine uses the standard single-precision operations.
        # -mfprev1: the AC79's hardware FPU, as in the SDK's Makefiles; without
        # it every float operation is a library call and SHIMMER overruns the
        # audio block several times over. Legacy profiles hold no float code.
        # The raw pi32v2 driver/linker calls do not supply the target C SDK.
        flags.append("-mfprev1")
        if os.environ.get("CARAVEL_SHIMMER_OFF") == "1":
            flags.append("-DCARAVEL_SHIMMER_OFF=1")
        sdk = (Path("/opt/jieli") if use_docker() else toolchain()) / "pi32v2"
        flags += [f"-isystem{sdk / 'include'}"]
        math_libraries = [str(sdk / "lib" / f"{library}.a")
                          for library in ("libm", "libc", "libcompiler_rt")]
    # Explicit function attributes in size_fns.py restore DRONE/VA -Os
    # inlining while retaining V4's compact policy elsewhere.
    for flag in ("FELUCCA_FLASH", "FELUCCA_OTA", "FELUCCA_OTA_DRYRUN", "FELUCCA_OTA_RAMONLY", "FELUCCA_CDC",
                 "FELUCCA_UART", "FELUCCA_UAC", "FELUCCA_UAC_TONE", "FELUCCA_UAC_48K", "FELUCCA_ICONS", "FELUCCA_SLICE", "FELUCCA_FM4",
                 "FELUCCA_CDC_DEFAULT", "FELUCCA_UAC_AS_FIRST", "FELUCCA_CPU2", "FELUCCA_PAIR_MORPH", "FELUCCA_HOME_PERF", "FELUCCA_PERF_HW", "CARAVEL_DUALCORE_D1", "CARAVEL_REVERB_MINIMAL",
                 "CARAVEL_ACTION_BANKS", "FELUCCA_RANDOM_MORPH", "CARAVEL_STASIS_EXPAND", "CARAVEL_STASIS2", "CARAVEL_STASIS_SCOPE_V6", "CARAVEL_STASIS_SOURCE_JOIN_EXPERIMENT", "CARAVEL_STASIS_SOURCE_JOIN_LUT_EXPERIMENT", "CARAVEL_AUDIO_RAM", "CARAVEL_ELASTIC_P1", "CARAVEL_ELASTIC_PLAYABLE", "CARAVEL_UX_LAYERS", "CARAVEL_UX_EVOLVE", "CARAVEL_UX_BUILD_FX_PLAY_STYLE", "CARAVEL_TRACK_RAILS", "CARAVEL_SLIM", "CARAVEL_FORMAT2", "CARAVEL_UX_CAPTURE", "CARAVEL_AFTERBURNER", "CARAVEL_FX_ARCH_V2", "CARAVEL_UX_SHARED_PAGES"):
        v = os.environ.get(flag)    # unset: the default in firmware/src/felucca.c
        if v in ("0", "1"):
            flags.append(f"-D{flag}={v}")
    v = os.environ.get("CARAVEL_PHYS_BBD", "")   # core.h: 1 PHYS model BBD, +2 LINE, +4 ->SHP moves FDBK, +8 the looped model
    if v.isdigit() and int(v) < 16:
        flags.append(f"-DCARAVEL_PHYS_BBD={v}")
    v = os.environ.get("FELUCCA_USB_LAYOUT")   # firmware/src/usb.c: how the USB composite presents itself (#67), 0..3
    if v in ("0", "1", "2", "3"):
        flags.append(f"-DFELUCCA_USB_LAYOUT={v}")
    flags.append(f'-DFELUCCA_ID="{PRODUCT}"')
    if VERSION:
        flags.append(f'-DFELUCCA_VERSION="{VERSION}"')
    # felucca.c goes to LLVM IR without the optimizer, the main-loop functions (UI, stores, editor) are
    # marked minsize (tools/size_fns.py), then the IR is compiled at -Os. FELUCCA_SIZE=0: -Os everywhere
    size = os.environ.get("FELUCCA_SIZE") != "0"
    audio_ram = os.environ.get("CARAVEL_AUDIO_RAM", "1") != "0"
    cmain = (("cc", *flags, "-S", "-emit-llvm", "-Xclang", "-disable-llvm-optzns", "-c",
              FW / "src" / "felucca.c", "-o", OUT / "felucca.ll") if size or audio_ram else
             ("cc", *flags, "-c", FW / "src" / "felucca.c", "-o", OUT / "felucca.o"))
    (OUT / "fm1_cpu1.o").unlink(missing_ok=True)
    tc_all(("cc", "-c", FW / "crt0.S", "-o", OUT / "crt0.o"),
           ("cc", "-c", FW / "hal" / "fm1_vec.S", "-o", OUT / "fm1_vec.o"),
           ("cc", "-c", FW / "hal" / "fm1_isr.S", "-o", OUT / "fm1_isr.o"),
           *([("cc", "-c", FW / "hal" / "fm1_cpu1.S", "-o", OUT / "fm1_cpu1.o")] if CPU2 else []),
           cmain)
    if size:
        subprocess.run([sys.executable, SRC / "tools" / "size_fns.py", OUT / "felucca.ll", OUT / "felucca_size.ll"],
                       check=True)
    if size or audio_ram:
        codeflags = [f for f in flags if not f.startswith(("-I", "-D", "-W"))]
        # Merge statics into one addressed block only where several uses share it. Without this the image is a few KB
        # larger and one new 4-byte variable could move the grouping and cost ~0.5 KB of code.
        codeflags += ["-mllvm", "-global-merge-ignore-single-use=false"]
        source_ir = OUT / ("felucca_size.ll" if size else "felucca.ll")
        if audio_ram:
            tc("cc", *codeflags, "-S", "-emit-llvm", source_ir, "-o", OUT / "felucca_opt.ll")
            subprocess.run([sys.executable, SRC / "tools" / "audio_ram_ir.py",
                            OUT / "felucca_opt.ll", OUT / "felucca_audio.ll"], check=True)
            tc("cc", *codeflags, "-Xclang", "-disable-llvm-optzns", "-c",
               OUT / "felucca_audio.ll", "-o", OUT / "felucca.o")
        else:
            tc("cc", *codeflags, "-c", source_ir, "-o", OUT / "felucca.o")
    elf = OUT / "felucca.elf"
    tc("pi32v2/bin/ld", "-T", FW / "app.ld", OUT / "crt0.o", OUT / "fm1_vec.o", OUT / "fm1_isr.o",
       *([OUT / "fm1_cpu1.o"] if CPU2 else []), OUT / "felucca.o", *math_libraries, "-o", elf)
    for sect in ("text.bin", "data.bin", "ramtext.bin", "audiotext.bin", "c1text.bin"):
        (OUT / sect).unlink(missing_ok=True)
    *_, syms, dis, rt = tc_all(("common/bin/objcopy", "-O", "binary", "-j", ".text", elf, OUT / "text.bin"),
                               ("common/bin/objcopy", "-O", "binary", "-j", ".data", elf, OUT / "data.bin"),
                               ("common/bin/objcopy", "-O", "binary", "-j", ".ram_text", elf, OUT / "ramtext.bin"),
                               *([("common/bin/objcopy", "-O", "binary", "-j", ".audio_text", elf, OUT / "audiotext.bin")] if audio_ram else []),
                               *([("common/bin/objcopy", "-O", "binary", "-j", ".c1_text", elf, OUT / "c1text.bin")]
                                 if CPU2 else []),
                               ("common/bin/objdump", "-t", elf),
                               ("common/bin/objdump", "-d", elf),
                               ("common/bin/objdump", "-d", "-j", ".ram_text", *(("-j", ".c1_text") if CPU2 else ()),
                                elf))
    (OUT / "felucca.dis").write_text(dis)

    def symv(name):
        return int(re.search(r"^([0-9a-f]+) .*\s" + name + r"$", syms, re.M).group(1), 16)
    img = bytearray((OUT / "text.bin").read_bytes())
    # RAM code and data follow .text at their load addresses; main copies each by words
    for sect, lname in (("ramtext.bin", "_rt_load"), ("audiotext.bin", "_audio_load"), ("c1text.bin", "_c1_load"), ("data.bin", "_data_load")):
        load = symv(lname)
        if load % 4:
            raise SystemExit(f"{lname} {load:#x} is not word aligned")
        blob = (OUT / sect).read_bytes() if (OUT / sect).exists() else b""
        if blob:
            if load - APP_XIP < len(img):
                raise SystemExit(f"{lname} overlaps the image")
            img += b"\xff" * (load - APP_XIP - len(img))
            img += blob
    img += b"\xff" * (-len(img) % 4)
    (OUT / "felucca.bin").write_bytes(img)
    subprocess.run([sys.executable, SRC / "tools/check_audio_ram.py"], check=True)
    return bytes(img), syms, dis, rt


def check(img, syms, dis, rt):
    errors, notes = [], []
    m = re.search(r"^([0-9a-f]+) .*\s_start$", syms, re.M)
    if not m or int(m.group(1), 16) != APP_XIP:
        errors.append(f"_start is not at {APP_XIP:#x}")
    if img[:4] != bytes.fromhex("04818000"):
        errors.append(f"image starts with {img[:4].hex()}, not the entry stub")
    # RAM code runs with the flash off: no calls into XIP. The second core's waiting loop (.c1_text) calls only its
    # job, through the pointer core 0 handed it (a register: "call rN")
    sect, rt_calls, c1_calls, c1_insns, rt_insns = None, [], [], 0, 0
    for ln in rt.splitlines():
        mm = re.match(r"^Disassembly of section (\S+):", ln)
        if mm:
            sect = mm.group(1)
            continue
        if not LINE.match(ln):
            continue
        if sect == ".c1_text":
            c1_insns += 1
            if re.search(r"\bcall\b", ln) and not re.search(r"\bcall\s+r\d+\b", ln):
                c1_calls.append(ln.strip())
        else:
            rt_insns += 1
            if re.search(r"\bcall\b", ln):
                rt_calls.append(ln.strip())
    if rt_calls:
        errors.append(f".ram_text contains calls: {rt_calls[:3]}")
    else:
        notes.append(f".ram_text: {rt_insns} insns, no calls")
    c1_syms = re.findall(r"\s(fm1_c1_\w+|_c1_ustack\w*|_c1_sstack\w*)$", syms, re.M)
    if not CPU2:                    # FELUCCA_CPU2=0: nothing of the second core (no stack, waiting loop, mailbox)
        if c1_insns or c1_syms:
            errors.append(f"FELUCCA_CPU2=0 build holds second-core code or data: {sorted(set(c1_syms))[:4]}")
        else:
            notes.append("one core: no second-core code, stack or mailbox")
    elif c1_calls:
        errors.append(f".c1_text calls other than its job: {c1_calls[:3]}")
    elif not c1_insns:
        errors.append(".c1_text: the second core's waiting loop is missing (firmware/hal/fm1_cpu1.h fm1_c1_main)")
    else:
        notes.append(f".c1_text: {c1_insns} insns, only its job called")
    for ln in dis.splitlines():     # nothing may call or load an address in the chip ROM
        mm = LINE.match(ln)
        if not mm:
            continue
        for v in re.findall(r"= (-?\d+) <|call -?\d+ <[^:>]*: ([0-9a-f]+) >", mm.group(3)):
            val = (int(v[0]) & 0xFFFFFFFF) if v[0] else int(v[1], 16) & 0xFFFFFFFF
            if 0xFFC00000 <= val < 0xFFD00000:
                errors.append(f"reference to ROM address {val:#010x}")
    if len(img) > APP_SLOT:
        errors.append(f"image {len(img)} B exceeds the app slot")

    def sym(name):
        mm = re.search(r"^([0-9a-f]+) .*\s" + name + r"$", syms, re.M)
        return int(mm.group(1), 16) if mm else 0
    region = ld_regions()
    ram_org, ram_len = region["RAM"]
    pool_len = region["POOL"][1]
    bss = sym("_bss_end") - ram_org
    pool = sym("_pool_end") - sym("_pool_start")
    notes.append(f"image {len(img)} B; RAM .data+.bss {bss} B of {ram_len}; pool {pool} B of {pool_len}")
    if region["RAM"][0] + ram_len != region["POOL"][0]:
        errors.append("app.ld: POOL does not start where RAM ends")
    if ram_len - bss < 4096:                      # keep >= 4 KiB of .bss spare (state the audio side touches)
        errors.append(f"RAM headroom {ram_len - bss} B < 4096 B")
    if pool_len - pool < 8192:                    # keep >= 8 KiB of the pool spare
        errors.append(f"pool headroom {pool_len - pool} B < 8192 B")
    return errors, notes


# Every hardware register access lives in hal/. In src/, engines/src/ and loader/ (comments stripped):
#  - no volatile pointer cast, except of a C object's address (`*(volatile T *)&x`: a read-once
#    of a RAM flag shared with an ISR, e.g. usb.c ota_wire_send);
#  - no literal in a register or reserved window (core SFRs 0x10000-0x13FFF, SFC 0x40000-0x43FFF,
#    GPIO/IOMAP 0x50000-0x51FFF, CPU 0x1EE0000-0x1EEFFFF, RAM top 0x01C7F000- (boot info,
#    mailbox, vectors), XIP 0x02000000-0x020FFFFF);
#  - no inline asm, except the empty compiler barrier RING_PUBLISH() (emits no instruction);
#  - no HAL register macro (a hal/ #define that is, or expands to, a volatile access).
# Linker symbols (_bss_start[], _rt_load[], ...) are plain C objects and pass.
MMIO_LIT = re.compile(r"\b0x0*(1[0-3][0-9a-f]{3}|4[0-3][0-9a-f]{3}|5[01][0-9a-f]{3}|1ee[0-9a-f]{4}|"
                      r"1c7f[0-9a-f]{3}|20[0-9a-f]{5})u?l?\b", re.I)
MMIO_CAST = re.compile(r"\(\s*(?:const\s+)?volatile\b[^()]*\*\s*\)(?!\s*&)")
MMIO_ASM = re.compile(r"\b(?:__asm__|asm)\b(?!\s+volatile\s*\(\s*\"\"\s*:::\s*\"memory\"\s*\))")


def mmio_check():
    def strip(s):
        s = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S)
        return re.sub(r"//[^\n]*", "", s)
    defs = {}
    for h in sorted((FW / "hal").glob("*.h")):
        for m in re.finditer(r"^#define\s+(\w+)(?:\([^)]*\))?\s+(.*)$", strip(h.read_text()), re.M):
            defs[m.group(1)] = m.group(2)
    regs = {n for n, b in defs.items() if re.search(r"\bvolatile\b", b)}
    while True:                                   # macros built on register macros (FM1_WR_LIMIT_H -> FM1_X2)
        more = {n for n, b in defs.items() if n not in regs and set(re.findall(r"\w+", b)) & regs}
        if not more:
            break
        regs |= more
    errors = []
    for f in sorted([*(FW / "src").glob("*.[ch]"), *(FW / "engines" / "src").glob("*.[ch]"),
                     *(FW / "loader").glob("*.c")]):
        for no, ln in enumerate(strip(f.read_text()).splitlines(), 1):
            where = f"{f.relative_to(FW)}:{no}"
            for rx, what in ((MMIO_LIT, "register/window address"), (MMIO_CAST, "volatile pointer cast"),
                             (MMIO_ASM, "inline asm")):
                m = rx.search(ln)
                if m:
                    errors.append(f"{where}: {what} outside hal/ ({m.group(0).strip()}); add a hal/ helper")
            used = set(re.findall(r"\b[A-Z_][A-Z0-9_]*\b", ln)) & regs
            if used:
                errors.append(f"{where}: HAL register macro {sorted(used)[0]} outside hal/; use a hal/ helper")
    return errors


def main():
    global PRODUCT, VERSION
    ap = argparse.ArgumentParser()
    modes = ap.add_mutually_exclusive_group()
    modes.add_argument("--release", metavar="VERSION",
                       help="verified release folder; requires committed, clean Git source")
    modes.add_argument("--binary-version", metavar="VERSION",
                       help="binary build only with release version/product; no Git or verified release folder")
    ap.add_argument("--sdk", type=Path, help="JieLi AC79 SDK checkout (default: $AC79_SDK)")
    a = ap.parse_args()
    PRODUCT, VERSION = "FM-1_900", None
    name = "caravel.fwsc"
    snapshot = None
    version = a.release if a.release is not None else a.binary_version
    mode = "release" if a.release is not None else "binary-version"
    if version is not None:         # X.Y.Z and X.Y.Z.W retain X.Y's package identity
        try:
            PRODUCT = release_artifacts.identity(version)
            release_artifacts.guard_output_tree(SRC)
            if a.release:
                snapshot = release_artifacts.source_snapshot(SRC)
        except release_artifacts.ReleaseError as error:
            raise SystemExit(f"{mode}: {error}")
        VERSION = "v" + version.lower()   # same canonical compiler override in both versioned modes
        name = f"caravel-{version}.fwsc"
        if a.release:
            (OUT / f"release-{version}.build.json").unlink(missing_ok=True)
    if version is None:             # a development build says so on the device (the splash, ABOUT): the source's version and "-dev"
        m = re.search(r'^#define FELUCCA_VERSION "([^"]+)"', (FW / "src" / "felucca.c").read_text(encoding="utf-8"), re.M)
        if m and not m[1].endswith("-dev"):
            VERSION = m[1] + "-dev"
    if os.environ.get("FELUCCA_PERF_HW")=="1":
        if os.environ.get("FELUCCA_HOME_PERF")!="1" or os.environ.get("FELUCCA_PAIR_MORPH")!="1":
            raise SystemExit("Performance storage requires HOME_PERF=1 and PAIR_MORPH=1")
        if CPU2 and os.environ.get("CARAVEL_DUALCORE_D1")!="1":
            raise SystemExit("Performance + CPU2 requires the validated dual-core path")
    if not (FW / "engines" / "src" / "felucca_engine.h").exists():
        raise SystemExit("firmware/engines is empty: the Felucca-Engines submodule "
                         "(git submodule update --init, or clone with --recurse-submodules)")
    fm1pkg_make.SDK = a.sdk
    for rel, sha in SDK_SHA256.items():          # fail early without the SDK
        if hashlib.sha256(fm1pkg_make.sdk_file(rel)).hexdigest() != sha:
            message = f"SDK {rel} differs from AC79NN_SDK_V1.2.1; the package will not match the reference"
            if version is not None or os.environ.get("FELUCCA_PERF_HW")=="1":
                raise SystemExit(f"{mode}: {message}")
            print(f"warning: {message}")
    OUT.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(2) as ex:
        gen, ldr = ex.submit(generate), ex.submit(build_loader)
        gen.result()
        ota = ldr.result()
    img, syms, dis, rt = build_app()
    errors, notes = check(img, syms, dis, rt)
    if os.environ.get("FELUCCA_PERF_HW") == "1":
        subprocess.run([sys.executable, SRC / "tools/check_perf_audio.py", OUT / "felucca.dis"], check=True)
        subprocess.run([sys.executable, SRC / "tests/target_budget.py", OUT / "felucca.dis",
                        SRC / "tests/target_budget.txt"], check=True)
    hal_err = mmio_check()
    errors += hal_err
    if not hal_err:
        notes.append("register access: hal/ only (src/, engines/src/, loader/ clean)")
    for n in notes:
        print("  ok   ", n)
    for e in errors:
        print("  FAIL ", e)
    if errors:
        raise SystemExit("build: checks failed")
    pkg = fm1pkg_make.ufw(fm1pkg_make.flash_image(img, fm1pkg_make.KEY), ota, PRODUCT)
    (OUT / name).write_bytes(pkg)
    att = SRC / "assets" / "samples-cc0" / "ATTRIBUTION.txt"
    if att.exists():
        shutil.copy(att, OUT / "ATTRIBUTION.txt")
    print(f"app      {OUT / 'felucca.bin'}  {len(img)} B")
    print(f"loader   {LDR / 'ota.bin'}  {len(ota)} B")
    print(f"package  {OUT / name}  {len(pkg)} B, identity {PRODUCT}")
    if a.release:
        try:
            release_artifacts.record_build(SRC, a.release, snapshot, a.sdk)
            rel = release_artifacts.release(SRC, a.release, sdk=a.sdk)
        except release_artifacts.ReleaseError as error:
            raise SystemExit(f"release: {error}")
        print(f"release  {rel}/ (source, package, notices and checksums verified)")
    elif a.binary_version:
        print("binary build only: not a verified release folder; no build record, source archive or release assembly")
    return 0


if __name__ == "__main__":
    sys.exit(main())
