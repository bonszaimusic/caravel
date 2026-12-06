#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""Install a Felucca package (.fwsc) on an FM-1 over USB-MIDI.

The same update as the web installer (web/fm1ota.js): step 1, the
running firmware reads parts of the package and starts the update loader;
step 2, the loader reads the whole package and writes it. In both steps the
device asks (SysEx read requests on the logical image) and we answer. Then
the FM-1 restarts and the installed identity is checked.

  fm1_install.py PACKAGE.fwsc --target-generation 2 [--release-record release-build.json]
  fm1_install.py CLASSIC.fwsc --target-generation 1 --classic-backup old.zip
  fm1_install.py FM-1.fwsc --target-generation stock  (the pinned official V15)
  fm1_install.py --info [--port NAME]

The generation 2 target (Caravel 1.x and 2.x) needs the matching release-build.json beside the package or
selected with --release-record; its schema, version, product and package SHA
must agree. This checks artifact identity, not a publisher signature.
If the FM-1 is already in update mode, also select --recovery-backup with
a saved matching archive. Needs mido with python-rtmidi.

Exit codes: 0 done, 1 cancelled or other error, 2 bad arguments or package,
3 FM-1 not found, 4 connection lost or the device stopped, 5 timeout (no
loader / no restart), 6 wrong model, or another identity after the install.
"""
import argparse
import hashlib
import json
from dataclasses import dataclass
import queue
import re
import sys
import time
from pathlib import Path
import os
import caravel_generation as generation

HS_QUERY = bytes([0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7])
UPGRADE = bytes([0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7])
FINISH_CHECK, FINISH_WRITE = 0xE0000000, 0xF0000000
MAXDATA = 512
BLOCKS, BLK, KEEP = 20, 0x30, 0x2F
LOADER_MARK = b"FELUCCA-LOADER-1"
# the unmodified official FM-1 V15 (FM-1.fwsc from M-VAVE): returning to it is allowed without --force,
# as the web installer's "Return to official V15" (web/fm1pkg.js validateStockPackage)
STOCK_V15_SHA256 = "db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a"
CLASSIC_013_SHA256 = "a1d560684519667b4051b35630380874065853a20a353a4f9d279c2bfee208b7"
PORT_RE = re.compile(r"fm-1|felucca|caravel|ota|composite|sinco|usb-midi", re.I)   # never probe other gear

RISK_NOTICE = ("Installing custom firmware is at your own risk. A failed or interrupted update can leave the FM-1 unusable and\n"
               "need an FM-1 Transporter to recover it. This tool saves and verifies a complete backup before updating running Caravel. Keep an earlier matching backup for loader recovery.\n"
               "More: docs/installing.md in the Caravel repository.")

# seconds; the tests shorten them
DELAY = {"open": 0.3, "start": 2.0, "reply": 0.01, "loader": 3.0, "reboot": 3.0, "retry": 1.0,
         "poll": 1.0, "hs": 1.0, "idle_check": 8.0, "idle_write": 180.0,
         "wait_loader": 30.0, "wait_reboot": 40.0}

EXIT = {"usage": 2, "badpkg": 2, "notfound": 3, "model": 6, "lost": 4, "stopped": 4, "badreq": 4,
        "noloader": 5, "noreturn": 5, "mismatch": 6}


class InstallError(Exception):
    def __init__(self, code, msg):
        super().__init__(msg)
        self.code = code


@dataclass(frozen=True)
class VerifiedTarget:
    generation: str
    product: str
    image_sha256: str


def verify_target(raw, product, image, target, record_path=None):
    """Bind the selected target to bytes, never to a filename or text marker."""
    digest = hashlib.sha256(raw).hexdigest()
    if target == "1":
        if digest != CLASSIC_013_SHA256:
            raise InstallError("badpkg", "The Classic return requires the original published 0.13.0 package")
    elif target == "stock":
        if digest != STOCK_V15_SHA256:
            raise InstallError("badpkg", "The stock return requires the pinned official V15 package")
    elif target == "2":
        # These exact packages may never use the normal 1.x path, even if a
        # mistaken or fabricated record labels them as 1.x.
        if digest in (CLASSIC_013_SHA256, STOCK_V15_SHA256):
            raise InstallError("badpkg", "Classic/stock firmware requires its explicit return path")
        try:
            if record_path is None or Path(record_path).stat().st_size > 65536:
                raise ValueError("missing or oversized release record")
            record = json.loads(Path(record_path).read_text(encoding="utf-8"))
            version = record.get("version", "")
            if (record.get("schema") != 1 or not isinstance(version, str)
                    or not re.fullmatch(r"[12]\.[0-9]+\.[0-9]+(?:[-+][A-Za-z0-9.-]+)?", version)
                    or record.get("product") != product
                    or record.get("binaries", {}).get(f"caravel-{version}.fwsc") != digest):
                raise ValueError("release schema/version/product/package hash mismatch")
        except (OSError, ValueError, AttributeError, TypeError) as error:
            raise InstallError("badpkg", "1.x target requires its matching release-build.json: " + str(error)) from error
    else:
        raise InstallError("usage", "Select --target-generation 2, 1 (explicit Classic return), or stock")
    if product_of(raw) != product or logical_image(raw) != image:
        raise InstallError("badpkg", "Verified package and update image differ")
    return VerifiedTarget(target, product, hashlib.sha256(image).hexdigest())


# ------------------------------------------------------------ wire format ---

def pack7(data):
    out, acc, nb = [], 0, 0
    for b in data:
        acc |= b << nb
        nb += 8
        while nb >= 7:
            out.append(acc & 0x7F)
            acc >>= 7
            nb -= 7
    if nb:
        out.append(acc & 0x7F)
    return bytes(out)


def unpack7(s):
    out, acc, nb = [], 0, 0
    for b in s:
        acc |= (b & 0x7F) << nb
        nb += 7
        while nb >= 8:
            out.append(acc & 0xFF)
            acc >>= 8
            nb -= 8
    return bytes(out)


def response(addr, data, fl=0):
    n = len(data)
    body = bytearray([0x00, 0x59, 0x30, (n + 8) & 0xFF, ((n + 8) >> 8) & 0xFF, 0, fl])
    body += addr.to_bytes(4, "little") + bytes([n & 0xFF, (n >> 8) & 0xFF, 0]) + bytes(data)
    body.append(~sum(body[6:]) & 0xFF)
    return b"\xF0" + pack7(body) + b"\xF7"


def parse_request(pkt):
    """-> (flags, addr, len) or None"""
    if len(pkt) < 2 or pkt[0] != 0xF0 or pkt[-1] != 0xF7:
        return None
    u = unpack7(pkt[1:-1])
    if len(u) != 15 or u[:3] != b"\x00\x59\x30" or ~sum(u[6:14]) & 0xFF != u[14]:
        return None
    return u[6], int.from_bytes(u[7:11], "little"), int.from_bytes(u[11:14], "little")


class Identity:
    def __init__(self, text, model, version):
        self.text, self.model, self.version = text, model, version

    @property
    def loader(self):
        return self.model.lower().startswith("ota-")


def printable(b):
    """bytes from the device as text for the terminal: printable ASCII only (no escape sequences)"""
    return "".join(chr(c) if 32 <= c < 127 else "?" for c in b)


def parse_identity(pkt):
    if len(pkt) < 2 or pkt[0] != 0xF0 or pkt[-1] != 0xF7:
        return None
    d = unpack7(pkt[1:-1])
    if len(d) != 34 or d[:3] != b"\x00\x59\x11":
        return None
    txt = printable(d[6:33].rstrip(b"\0"))
    m = re.fullmatch(r"([^_]+)_(\d+)", txt)
    return Identity(txt, m[1], int(m[2])) if m else None


# --------------------------------------------------------------- package ---

def product_of(raw):
    """the package identity ("FM-1_906"): one marker byte after each of the first 20 blocks"""
    if len(raw) < BLOCKS * BLK:
        raise InstallError("badpkg", "not an FM-1 package (too short)")
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def logical_image(raw):
    """the image the device reads during an update: the package without the 20 marker bytes"""
    out = bytearray()
    for i in range(BLOCKS):
        out += raw[i * BLK:i * BLK + KEEP]
    return bytes(out + raw[BLOCKS * BLK:])


def model_of(text):
    return text.split("_")[0].removeprefix("ota-")


# ------------------------------------------------------------------ MIDI ---

class MidoLink:
    """one MIDI in/out pair with a SysEx queue"""

    def __init__(self, backend, in_name, out_name):
        import mido
        self.backend, self.name, self.mido = backend, in_name, mido
        self.q = queue.Queue()
        self.inp = mido.open_input(in_name, callback=self._rx)
        try:
            self.out = mido.open_output(out_name)
        except Exception:
            self.inp.close()
            raise
        time.sleep(DELAY["open"])   # CoreMIDI may drop a message sent just after opening

    def _rx(self, msg):
        if msg.type == "sysex":
            self.q.put(bytes([0xF0, *msg.data, 0xF7]))

    @property
    def lost(self):
        return self.name not in self.backend.input_names()

    def send(self, pkt):
        try:
            self.out.send(self.mido.Message("sysex", data=pkt[1:-1]))
            return True
        except Exception:
            return False

    def read(self, timeout):
        try:
            return self.q.get(timeout=max(timeout, 0))
        except queue.Empty:
            return None

    def drain(self):
        while not self.q.empty():
            self.q.get_nowait()

    def close(self):
        for p in (self.inp, self.out):
            try:
                p.close()
            except Exception:
                pass


class MidoBackend:
    def __init__(self):
        import mido
        self.mido = mido

    def input_names(self):
        return list(dict.fromkeys(self.mido.get_input_names()))

    def output_names(self):
        return list(dict.fromkeys(self.mido.get_output_names()))

    def open(self, in_name, out_name):
        return MidoLink(self, in_name, out_name)


def pair_output(name, outs):
    if name in outs:
        return name
    base = re.sub(r"\s+\d+$", "", name)     # Windows numbers each port
    same = [o for o in outs if re.sub(r"\s+\d+$", "", o) == base]
    if len(same) == 1:
        return same[0]
    return outs[0] if len(outs) == 1 else None


# --------------------------------------------------------------- updater ---

class Device:
    def __init__(self, link, ident, name):
        self.link, self.id, self.name = link, ident, name


def handshake(link, tries=3):
    link.drain()
    for _ in range(tries):
        if not link.send(HS_QUERY):
            return None
        end = time.monotonic() + DELAY["hs"]
        while (left := end - time.monotonic()) > 0:
            p = link.read(left)
            if p is None:
                break
            ident = parse_identity(p)
            if ident:
                return ident
    return None


class Updater:
    def __init__(self, backend, port=None):
        self.backend = backend
        self.port = port

    def candidates(self, only_port):
        names = self.backend.input_names()
        if self.port:
            mine = [n for n in names if self.port.lower() in n.lower()]
            if only_port:
                return mine
            return mine + [n for n in names if n not in mine and PORT_RE.search(n)]
        return [n for n in names if PORT_RE.search(n)]

    def find(self, want=None, only_port=True):
        """the first matching port that answers the handshake (and want(identity))"""
        outs = self.backend.output_names()
        for name in self.candidates(only_port):
            out = pair_output(name, outs)
            if not out:
                continue
            try:
                link = self.backend.open(name, out)
            except Exception:
                continue
            ident = handshake(link, 2)
            if ident and (want is None or want(ident)):
                return Device(link, ident, name)
            link.close()
        return None

    def wait_for(self, want, secs):
        end = time.monotonic() + secs
        while time.monotonic() < end:
            dev = self.find(want, only_port=False)
            if dev:
                return dev
            time.sleep(DELAY["retry"])
        return None

    def serve(self, link, image, finish, idle, progress):
        """answer read requests until the device asks for `finish`; -> (served, finished, lost)"""
        served, last = 0, time.monotonic()
        while True:
            pkt = link.read(DELAY["poll"])
            if pkt is None:
                if link.lost:
                    return served, False, True
                if time.monotonic() - last > idle:
                    return served, False, False
                continue
            r = parse_request(pkt)
            if not r:
                continue
            fl, addr, n = r
            last = time.monotonic()
            if addr in (FINISH_CHECK, FINISH_WRITE):
                link.send(response(addr, b"success\0"))
                if addr == finish:
                    return served, True, False
                continue
            if n > MAXDATA or addr + n > len(image):
                raise InstallError("badreq", f"the device asked for {addr:#x}+{n}, outside the package")
            time.sleep(DELAY["reply"])
            if not link.send(response(addr, image[addr:addr + n], fl)):
                return served, False, True
            served += 1
            progress(served, addr + n)

    def check(self, dev, image, step):
        """step 1: the running firmware checks the package and starts the loader"""
        try:
            source, _, _ = generation.identify(dev.link)
        except (ValueError, TimeoutError) as error:
            dev.link.close()
            raise InstallError("generation", str(error)) from error
        step("start", dev.id.text)
        dev.link.send(generation.update_entry(source))
        time.sleep(DELAY["start"])
        served, finished, lost = self.serve(dev.link, image, FINISH_CHECK, DELAY["idle_check"],
                                            lambda k, end: step("check", k))
        dev.link.close()
        if not finished:
            raise InstallError("lost" if lost else "stopped",
                               f"the FM-1 {'was disconnected' if lost else 'stopped answering'} after "
                               f"{served} requests; nothing was written")
        step("loader")
        time.sleep(DELAY["loader"])
        ota = self.wait_for(lambda i: i.loader, DELAY["wait_loader"])
        if not ota:
            raise InstallError("noloader", "the update loader did not appear. Replug the USB cable and "
                                           "run the install again: the FM-1 stays in update mode until it is done")
        return ota

    def write(self, ota, image, step):
        """step 2: the loader reads and writes the whole package, then restarts"""
        step("write", 0)
        if not ota.id.loader:
            raise InstallError("generation", "Loader entry requires an identified update loader")
        # Both loader generations report ota-FM-1; each ignores the other entry.
        ota.link.send(generation.update_entry(2))
        ota.link.send(UPGRADE)
        time.sleep(DELAY["start"])
        served, finished, lost = self.serve(ota.link, image, FINISH_WRITE, DELAY["idle_write"],
                                            lambda k, end: step("write", min(99, end * 100 // len(image))))
        ota.link.close()
        if not finished:
            raise InstallError("lost" if lost else "stopped",
                               f"the loader {'was disconnected' if lost else 'stopped answering'} after "
                               f"{served} requests. Replug the USB cable and run the install again to finish")
        step("write", 100)

    def verify(self, product, step):
        step("reboot")
        time.sleep(DELAY["reboot"])
        back = self.wait_for(lambda i: not i.loader, DELAY["wait_reboot"])
        if not back:
            raise InstallError("noreturn", "the FM-1 did not come back: power-cycle it")
        back.link.close()
        if back.id.text != product:
            raise InstallError("mismatch", f"written, but the FM-1 reports {back.id.text} (expected {product})")
        step("done", back.id.text)
        return back.id.text

    def install(self, dev, image, product, step=lambda *a: None, *, verified_target=None):
        """running firmware -> loader -> new firmware; dev from find(). A device already in
        update mode only needs the write."""
        if (not isinstance(verified_target, VerifiedTarget) or verified_target.product != product
                or verified_target.image_sha256 != hashlib.sha256(image).hexdigest()):
            dev.link.close()
            raise InstallError("badpkg", "Verify the target package and release record before installing")
        if model_of(dev.id.text) != model_of(product):
            dev.link.close()
            raise InstallError("model", f"the device is {dev.id.text}, the package is for {product}")
        ota = dev if dev.id.loader else self.check(dev, image, step)
        self.write(ota, image, step)
        return self.verify(product, step)


# ------------------------------------------------------------------- CLI ---

def load_package(path, force, *, with_raw=False):
    try:
        raw = open(path, "rb").read()
    except OSError as e:
        raise InstallError("badpkg", f"cannot read {path}: {e.strerror}")
    product = product_of(raw)
    if not re.fullmatch(r"[^_]+_\d+", product):
        raise InstallError("badpkg", f"{path}: not an FM-1 package (identity {product!r})")
    official = hashlib.sha256(raw).hexdigest() == STOCK_V15_SHA256
    if LOADER_MARK not in raw and not official and not force:
        raise InstallError("badpkg", f"{path}: no Felucca update loader in this package; only Felucca's own "
                                     "packages and the unmodified official V15 (FM-1.fwsc) are installed "
                                     "(--force overrides)")
    result = (product, logical_image(raw))
    return (*result, raw) if with_raw else result


def not_found(up):
    names = up.backend.input_names()
    where = f"no MIDI port matching {up.port!r} answered" if up.port else "FM-1 not found"
    return InstallError("notfound", f"{where} (USB data cable? another app using it?)"
                        f"\n  MIDI inputs: {', '.join(names) if names else '(none)'}")


class Progress:
    def __init__(self, out):
        self.out, self.line = out, False

    def __call__(self, k, a=None):
        if k == "check":
            self.put(f"checking the package ({a} reads)")
        elif k == "write":
            self.put(f"writing {a:3d}%")
        else:
            self.end()
            msg = {"start": f"starting the update on {a}", "loader": "switching to update mode",
                   "reboot": "restarting", "done": f"done: the FM-1 runs {a}"}[k]
            print(msg, file=self.out, flush=True)

    def put(self, s):
        print(f"\r{s}\033[K", end="", file=self.out, flush=True)
        self.line = True

    def end(self):
        if self.line:
            print(file=self.out, flush=True)
            self.line = False


def run(a, backend, out, ask):
    up = Updater(backend, a.port)
    if a.info:
        dev = up.find()
        if not dev:
            raise not_found(up)
        dev.link.close()
        mode = "update loader (update not finished)" if dev.id.loader else "running"
        print(f"{dev.id.text}  [{mode}]  port: {dev.name}", file=out)
        return 0
    product, image, raw = load_package(a.package, a.force, with_raw=True)
    target = getattr(a, "target_generation", None)
    if target not in ("1", "2", "stock"):
        raise InstallError("usage", "Select --target-generation 2, 1 (explicit Classic return), or stock")
    record = getattr(a, "release_record", None) or Path(a.package).with_name("release-build.json")
    verified_target = verify_target(raw, product, image, target, record)
    print(f"package: {product}  ({a.package})", file=out)
    dev = up.find()
    if not dev:
        raise not_found(up)
    print(f"device:  {dev.id.text}  ({dev.name})" + ("  in update mode: the write will be finished" if dev.id.loader else ""),
          file=out)
    if model_of(dev.id.text) != model_of(product):
        dev.link.close()
        raise InstallError("model", f"the device is {dev.id.text}, the package is for {product}")
    print(RISK_NOTICE, file=out)
    # The command-line route has the same generation and complete-backup gate.
    import caravel_backup as backup
    if target == "1":
        previous = getattr(a, "classic_backup", None)
        if not previous:
            dev.link.close()
            raise InstallError("usage", "Select --classic-backup with the pre-upgrade Classic 0.13 archive")
        fmt, items = backup.load_archive(previous)
        cap = items.get(0, b"")
        if fmt != 1 or len(cap) != 7200 or int.from_bytes(cap[4:8], "little") not in (4,5):
            dev.link.close()
            raise InstallError("generation", "The return needs a valid pre-upgrade Classic 0.13 backup")
    if dev.id.loader:
        previous = getattr(a, "recovery_backup", None)
        if not previous:
            dev.link.close()
            raise InstallError("usage", "Recovery cannot discover the former firmware; select --recovery-backup")
        fmt, _ = backup.load_archive(previous)
        if target in ("1","2") and fmt != int(target):
            dev.link.close()
            raise InstallError("generation", "Recovery backup and selected target generations differ")
    else:
        source, _, header = generation.identify(dev.link)
        if target == "1" and source != 2:
            dev.link.close()
            raise InstallError("generation", "Classic return requires a running 1.x device")
        client = backup.Client(dev.link, header)
        catalog = client.catalog()
        items = {k: client.get(k,catalog[k]) for k in backup.FORMATS[source][1]}
        for k, data in items.items():
            backup.validate(k,data,source)
        directory = Path(getattr(a,"backup_dir","."))
        name = directory / f"CaravelBackup{source}-{time.strftime('%Y%m%d-%H%M%S')}-{os.getpid()}-{time.time_ns()}.zip"
        with name.open("xb") as stream:
            backup.save_archive(stream,items,source)
        if backup.load_archive(name) != (source,items):
            raise InstallError("backup", "Saved backup did not verify; update refused")
        print(f"Complete backup saved and verified: {name}", file=out)
    if not a.yes and not ask("Install? Do not unplug the FM-1 while writing. [y/N] "):
        dev.link.close()
        print("cancelled", file=out)
        return 1
    prog = Progress(out)
    try:
        up.install(dev, image, product, prog, verified_target=verified_target)
    finally:
        prog.end()
    return 0


def ask_tty(prompt):
    try:
        return input(prompt).strip().lower() in ("y", "yes")
    except EOFError:
        return False


def main(argv=None, backend=None, out=sys.stdout, ask=ask_tty):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("package", nargs="?", help="Felucca package (.fwsc)")
    ap.add_argument("--info", action="store_true", help="print the identity of the connected FM-1")
    ap.add_argument("--port", metavar="NAME", help="MIDI port to use (part of its name)")
    ap.add_argument("--yes", action="store_true", help="do not ask for confirmation")
    ap.add_argument("--force", action="store_true", help="install a package without the Felucca loader marker")
    ap.add_argument("--target-generation", choices=("1","2","stock"), help="required install target; 1 is the explicit Classic 0.13 return")
    ap.add_argument("--release-record", type=Path, help="verified 1.x release-build.json (default: beside the package)")
    ap.add_argument("--classic-backup", type=Path, help="pre-upgrade Classic 0.13 ZIP backup for a return")
    ap.add_argument("--recovery-backup", type=Path, help="saved matching ZIP backup when already in the update loader")
    ap.add_argument("--backup-dir", type=Path, default=Path("."), help="directory for the automatically verified pre-update backup")
    a = ap.parse_args(argv)
    if bool(a.info) == bool(a.package):
        ap.error("give a PACKAGE.fwsc or --info")
    try:
        if backend is None:
            try:
                backend = MidoBackend()
            except ImportError:
                raise InstallError("usage", "needs mido and python-rtmidi (pip install mido python-rtmidi)")
        return run(a, backend, out, ask)
    except InstallError as e:
        print(f"error: {e}", file=sys.stderr)
        return EXIT.get(e.code, 1)
    except KeyboardInterrupt:
        print("\ninterrupted: if the FM-1 is in update mode, run the install again to finish", file=sys.stderr)
        return 130


if __name__ == "__main__":
    sys.exit(main())
