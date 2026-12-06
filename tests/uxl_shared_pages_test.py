# SPDX-License-Identifier: GPL-3.0-only
"""Compile actual UI source excerpts with synthetic dependencies.

Run: python3 tests/uxl_shared_pages_test.py
The fixture does not compile the entire firmware or prove ABI, LCD,
MIDI, DSP, persistence or hardware behavior. Both feature states are built.
"""
import argparse
import itertools
import os
import shlex
from pathlib import Path
import subprocess
import tempfile

CUTS = [
    ("#if CARAVEL_UX_SHARED_PAGES\nstatic uint32_t uxl_view_ng(uint32_t area);",
     "static void uxl_show_area(void)"),
    ("#if CARAVEL_UX_SHARED_PAGES\n/* Stable IDs", "static hp_ref_t uxl_ref("),
    ("#if CARAVEL_UX_SHARED_PAGES\nstatic uint32_t uxl_shared_group_for_id",
     "#if CARAVEL_UX_EVOLVE\n/* ------------------------------------------------------------------ EVOLVE"),
    ("#if CARAVEL_UX_SHARED_PAGES\n/* Bounded journal", "#if CARAVEL_STASIS2\n/* V5: B4 FREEZE"),
    ("#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES && CARAVEL_STASIS2\nstatic uint32_t uxl_fx_order(",
     "/* HARM area:"),
    ("#if CARAVEL_UX_SHARED_PAGES\n/* Numeric editing shared", "static void uxl_knob("),
    ("static const uint8_t UXL_FAM[UXL_N]", "/* Power-on (main.c"),
]


def excerpt(source):
    result = []
    for start, end in CUTS:
        i = source.index(start)
        j = source.index(end, i + len(start))
        result.append(source[i:j])
    return "\n".join(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path,
                        default=Path(__file__).resolve().parents[1] / "firmware/src/ui_uxl.c")
    parser.add_argument("--params", type=Path,
                        default=Path(__file__).resolve().parents[1] / "firmware/src/params.c")
    args = parser.parse_args()
    fixture = Path(__file__).resolve().with_suffix(".c")
    with tempfile.TemporaryDirectory(prefix="uxl-shared-") as d:
        tmp = Path(d)
        params = args.params.read_text()
        start = params.index("#if CARAVEL_UX_SHARED_PAGES\n/* Shared BUILD and PLAY lookup:")
        end = params.index("/* The final three FX V2 pages", start)
        (tmp / "shared-candidate-excerpt.c").write_text(params[start:end] + "\n" + excerpt(args.source.read_text()), encoding="utf-8")
        for shared, stasis, evolve, elastic in itertools.product((0, 1), repeat=4):
            if not evolve and elastic:
                continue
            flags = {"CARAVEL_UX_SHARED_PAGES": shared, "CARAVEL_STASIS2": stasis,
                     "CARAVEL_STASIS_EXPAND": stasis, "CARAVEL_UX_EVOLVE": evolve,
                     "CARAVEL_ELASTIC_P1": elastic}
            binary = tmp / "test"
            subprocess.run([*shlex.split(os.environ.get("CC", "gcc")), "-std=c11", "-O2", "-Wall",
                            "-Wextra", "-Werror", "-Wno-unused-function", "-Wno-unused-variable",
                            "-fsanitize=undefined,bounds", "-fno-sanitize-recover=all",
                            *[f"-D{k}={v}" for k, v in flags.items()],
                            "-I", str(tmp), str(fixture), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
