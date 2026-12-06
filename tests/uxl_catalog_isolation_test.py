# SPDX-License-Identifier: GPL-3.0-only
"""Isolated EVOLVE traversal regression, not a firmware/codec test.

Run with an unmodified baseline ui_uxl.c exported from git and the current
source tree. Only the named C functions are compiled; the fixture supplies
synthetic descriptors, owner resolution and a deliberately filtered view.
"""
import argparse
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile


def extract(source, names):
    result = []
    for name in names:
        matches = re.findall(r"^static (?:uint32_t|void|int) " + name +
                             r"\([^\n]*\)\n\{.*?^\}\n", source,
                             flags=re.M | re.S)
        if len(matches) != 1:
            raise ValueError(f"Expected exactly one definition of {name}")
        result.append(matches[0])
    return "".join(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--current", type=Path, default=Path(__file__).resolve().parents[1] / "firmware/src/ui_uxl.c")
    args = parser.parse_args()
    common = ("uxl_hp_sync", "uxl_morph_has")
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        baseline = args.baseline.read_text()
        current = args.current.read_text()
        old_names = ("uxl_default_target_ng",) + common if "static uint32_t uxl_default_target_ng(" in baseline else common
        baseline_excerpt = extract(baseline, old_names)
        if "static uint32_t uxl_default_target_ng_for(" in baseline:
            baseline_excerpt = ("#if CARAVEL_UX_SHARED_PAGES\n" +
                                extract(baseline, ("uxl_default_target_ng_for",)) +
                                "#endif\n" + baseline_excerpt)
            baseline_excerpt = re.sub(r"\buxl_default_target_ng_for\b",
                                      "baseline_default_target_ng_for", baseline_excerpt)
        (tmp / "baseline-excerpt.c").write_text(baseline_excerpt)
        explicit = ""
        if "static uint32_t uxl_default_target_ng_for(" in current:
            explicit = "#if CARAVEL_UX_SHARED_PAGES\n" + extract(current, ("uxl_default_target_ng_for",)) + "#endif\n"
        (tmp / "candidate-excerpt.c").write_text(explicit + extract(current, ("uxl_default_target_ng",) + common))
        command = shlex.split(os.environ.get("CC", "cc")) + [
            "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
            "-fsanitize=undefined", "-fno-sanitize-recover=all", "-I", str(tmp),
            str(Path(__file__).with_suffix(".c").resolve()), "-o", str(tmp / "test")]
        for shared in (0, 1):
            subprocess.run(command + [f"-DCARAVEL_UX_SHARED_PAGES={shared}"], check=True)
            subprocess.run([str(tmp / "test")], check=True)


if __name__ == "__main__":
    main()
