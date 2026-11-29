#!/usr/bin/env python3
"""Bounded auto-relaxation prefix regression; verify linked instruction bytes."""
import pathlib
import resource
import subprocess
import sys
import tempfile
import time

lwasm, lwlink = map(str, map(pathlib.Path, sys.argv[1:3]))


def limits():
    """Bound the run by CPU time (8 s: the quadratic case blows it, a
    patched lwasm needs well under 1 s), not wall clock, which a busy
    builder stretches.  The address-space cap is Linux only: macOS
    (aarch64-darwin) rejects RLIMIT_AS."""
    if sys.platform.startswith("linux"):
        memory = 512 * 1024 * 1024
        resource.setrlimit(resource.RLIMIT_AS, (memory, memory))
    resource.setrlimit(resource.RLIMIT_CPU, (8, 8))


with tempfile.TemporaryDirectory() as tmp:
    root = pathlib.Path(tmp)
    for n in (32, 64, 128, 256, 512):
        # Forward branch lengths remain unknown while parsing the prefix.
        source = [" pragma autobranchlength,noforwardrefmax", " section code"]
        for i in range(n):
            source += [f" lbra L{i}", f"L{i}:"]
        # Shared forward target: reverse propagation must avoid N whole sweeps.
        source += [" lbra End"] * n + ["End:"]
        common = bytearray()
        for remaining in range(n - 1, -1, -1):
            displacement = 2 * min(remaining, 64) + 3 * max(remaining - 64, 0)
            common += (bytes((0x20, displacement)) if displacement <= 127
                       else b"\x16" + displacement.to_bytes(2, "big"))
        # Mixed forward/backward boundary decisions after an unresolved prefix.
        source += [" lbra F127", " zmb 127", "F127: nop", " zmb 125",
                   " lbra F127", " lbra F128", " zmb 128", "F128: nop",
                   " zmb 126", " lbra F128"]
        boundaries = (b"\x20\x7f" + bytes(127) + b"\x12" + bytes(125)
                      + b"\x20\x80\x16\x00\x80" + bytes(128)
                      + b"\x12" + bytes(126) + b"\x16\xff\x7e")
        # Each branch spans the other branch's unresolved length. At gap=125
        # neither worst-case short proof succeeds; retain normal forced fallback.
        for gap in (123, 124, 125):
            source += [f"A{gap}: lbra B{gap}", f" zmb {gap}",
                       f" lbra A{gap}", f"B{gap}: rts"]
            if gap < 125:
                boundaries += (bytes((0x20, gap + 2)) + bytes(gap)
                               + bytes((0x20, (-gap - 4) & 255, 0x39)))
            else:
                boundaries += b"\x16\x00\x80" + bytes(gap) + b"\x16\xff\x7d\x39"
        # Both signed short and out-of-range long displacements are checked.
        source += ["back:", " nop", " lbra back", " lbra far", " zmb 130",
                   "far:", " rts", " endsect"]
        (root / "test.s").write_text("\n".join(source) + "\n")
        (root / "test.lnk").write_text("section code load 1000\nentry 1000\n")
        start = time.monotonic()
        subprocess.run([lwasm, "-9", "--obj", "-o", str(root / "test.o"),
                        str(root / "test.s")], check=True, preexec_fn=limits)
        subprocess.run([lwlink, "--format=raw", "--script=" + str(root / "test.lnk"),
                        "-o", str(root / "test.bin"), str(root / "test.o")],
                       check=True, preexec_fn=limits)
        expected = (b"\x20\x00" * n + common + boundaries
                    + b"\x12\x20\xfd\x16\x00\x82" + bytes(130) + b"\x39")
        actual = (root / "test.bin").read_bytes()
        assert actual == expected, (n, actual.hex(), expected.hex())
        print(f"PASS: branches N={n}: {len(actual)} bytes, {time.monotonic()-start:.4f}s")
