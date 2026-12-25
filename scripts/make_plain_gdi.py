#!/usr/bin/env python3
"""Make a GDI without a donor disc.  make_plain_gdi.py <out dir> <plain 1ST_READ.BIN> <title> [flat cart image]
Run in the toolchain container from the port root. Layout as kit/scripts/make_gdi.py: cart at LBA 320000, program at 450000.
IP.BIN: mkdcdisc's, device string changed to GD-ROM1/1, track table filled in as GDIBuilder does (GDromBuilder.cs UpdateIPBIN).
Emulator-verified only until docs/kb says otherwise. The output contains the game: never upload it."""
import pathlib, struct, subprocess, sys
S = 2048; T3, T4, BOOT, BOOT_SECS = 45000, 320000, 450000, 1728
out, ldr, title = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3]
cart = pathlib.Path(sys.argv[4]) if len(sys.argv) > 4 else None
out.mkdir(parents=True, exist_ok=True)
tools = next(p for p in (pathlib.Path("tools"), pathlib.Path("/w/ausfache2dreamcast/tools")) if (p / "mkdcdisc").exists())
run = lambda *c: subprocess.run([str(x) for x in c], check=True)
prog = ldr.read_bytes(); assert len(prog) <= BOOT_SECS * S, "program too big"
if cart:                                    # the disc position is compiled in: refuse a CDI program
    i = prog.find(struct.pack("<I", 0x0FADC0DE)); assert i >= 0
    fad = struct.unpack_from("<I", prog, i + 4)[0]; assert fad == T4 + 150, f"program built for FAD {fad}, not a GDI"
    assert cart.stat().st_size % S == 0 and T4 + cart.stat().st_size // S <= BOOT, "cart too big"
else: T4 = BOOT
tmp = out / "tmp"; (tmp / "fs").mkdir(parents=True, exist_ok=True)
run(tools / "mkdcdisc/build/mkdcdisc", "-q", "-b", ldr, "-o", tmp / "ip.cdi", "-I", "--allow-overwrite", "-N", "-n", title, "-H", "0619810")
ip = bytearray((tmp / "ip.iso").read_bytes()[:16 * S]); assert ip[0x25:0x2E] == b"CD-ROM1/1"
ip[0x25:0x2E] = b"GD-ROM1/1"
ip[0x100:0x104] = b"TOC1"
tracks = [T3, T4]
for t in range(97):
    v = (0x41 << 24 | tracks[t] + 150) if t < 2 else 0xFFFFFFFF
    struct.pack_into("<I", ip, 0x104 + 4 * t, v)
(tmp / "ip.bin").write_bytes(ip)
(tmp / "fs/1ST_READ.BIN").write_bytes(prog)
run("mkisofs", "-quiet", "-no-pad", "-iso-level", "1", "-V", "DCPORT", "-C", f"0,{T3}", "-G", tmp / "ip.bin", "-o", tmp / "t3.iso", tmp / "fs")
fs = bytearray((tmp / "t3.iso").read_bytes())
root = struct.unpack_from("<I", fs, 16 * S + 156 + 2)[0] - T3
i = fs.index(b"1ST_READ.BIN", root * S, (root + 1) * S) - 33
old = struct.unpack_from("<I", fs, i + 2)[0]
fs = fs[:(old - T3) * S]                    # the program itself lives in track 4
struct.pack_into("<I", fs, i + 2, BOOT); struct.pack_into(">I", fs, i + 6, BOOT)
fs += bytes(600 * S - len(fs))
(out / "track03.iso").write_bytes(fs)
(tmp / "empty").mkdir(exist_ok=True)
run("mkisofs", "-quiet", "-no-pad", "-iso-level", "1", "-V", "DCPORT", "-o", tmp / "t1.iso", tmp / "empty")
t1 = (tmp / "t1.iso").read_bytes(); (out / "track01.iso").write_bytes(t1 + bytes(600 * S - len(t1)))
(out / "track02.raw").write_bytes(bytes(600 * 2352))
with open(out / "track04.iso", "wb") as f:
    if cart:
        with open(cart, "rb") as c:
            while b := c.read(1 << 22): f.write(b)
        f.write(bytes((BOOT - T4) * S - f.tell()))
    f.write(prog + bytes(BOOT_SECS * S - len(prog)))
(out / "disc.gdi").write_text(f"4\n1 0 4 2048 track01.iso 0\n2 600 0 2352 track02.raw 0\n3 {T3} 4 2048 track03.iso 0\n4 {T4} 4 2048 track04.iso 0\n")
run("rm", "-rf", tmp)
print("OK", out)
