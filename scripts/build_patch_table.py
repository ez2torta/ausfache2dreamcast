#!/usr/bin/env python3
"""Write build/patch_table.h: every change made to the game's boot program.
Sites and evidence: docs/kb/boot-binary.md §6-8 and §10. Mechanism, with old-byte checks: kit/scripts/patchgen.py.
All addresses below are RAM addresses; cart offset = address - 0x8c020000.
"""
import json, pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "kit/scripts"))
from patchgen import Gen  # noqa: E402
import port_def  # noqa: E402

BASE = 0x8C020000
CART = {  # register literal -> register it holds
    0x8C027F2C: 0x7000, 0x8C063D0C: 0x703C, 0x8C063D14: 0x7014, 0x8C063EC4: 0x7000, 0x8C063EC8: 0x7004,
    0x8C063ED4: 0x7008, 0x8C063FCC: 0x7004, 0x8C063FD4: 0x7000, 0x8C063FD8: 0x7014, 0x8C063FDC: 0x7010,
    0x8C063FE8: 0x700C, 0x8C064520: 0x700C, 0x8C065598: 0x7068,
    0x8C063D04: 0x7418, 0x8C063E00: 0x74B8, 0x8C063E04: 0x7480, 0x8C063E08: 0x7484, 0x8C063E0C: 0x7490,
    0x8C063E10: 0x74A4, 0x8C063EBC: 0x7418, 0x8C063FC8: 0x7418, 0x8C063FEC: 0x7404, 0x8C063FF0: 0x7408,
    0x8C063FF4: 0x740C, 0x8C065408: 0x7418, 0x8C065574: 0x7418, 0x8C0656DC: 0x7418, 0x8C0658AC: 0x7418,
    0x8C0C1258: 0x7418,         # register-init list; 0x8c0c1320-28 (crash dump, read only) stay
}
MAPLE = {
    0x8C026B58: 0x6C00, 0x8C0640E4: 0x6C14, 0x8C064224: 0x6C04, 0x8C0642C4: 0x6C04, 0x8C0643F0: 0x6C04,
    0x8C064558: 0x6C14, 0x8C064560: 0x6C8C, 0x8C064568: 0x6C80, 0x8C06456C: 0x6C10, 0x8C064570: 0x6C04,
    0x8C064574: 0x6C18,
    0x8C0C10D0: 0x6C04, 0x8C0C10D8: 0x6C10, 0x8C0C10E0: 0x6C14, 0x8C0C10E8: 0x6C80, 0x8C0C10F0: 0x6C8C,
    0x8C0C10F8: 0x6CE8, 0x8C0C1250: 0x6C18,         # init list; 0x8c0c1318/1c (crash dump) stay
}
HOOKS = [   # function entry, its first opcode, shim function
    (0x8C0287A2, 0x2FE6, "shim_cart_service"), (0x8C028778, 0xE058, "shim_cart_settle"),
    (0x8C063ED8, 0x2FE6, "shim_cart_boot_dma"), (0x8C063E7E, 0xD212, "shim_cart_pio"),
]
WINDOWS = [ # boot-time Maple "enable, start, poll" runs
    ("a", 0x8C0641BC, "2e72 2572 6252 2228 8bfc 2ec2"), ("b", 0x8C0642A6, "2e72 2572 6252 2228 8bfc"),
    ("c", 0x8C064338, "2e72 2572 6252 2228 8bfc 2ec2"), ("d", 0x8C0643BC, "2e72 2572 6252 2228 8bfc 2ec2"),
    ("e", 0x8C0644F4, "2c52 2452 6242 2228 8bfc 2c72"),
]

def build():
    g = Gen(dat=(ROOT / port_def.DAT).read_bytes(), iface_text=(ROOT / "shims/include/shim_iface.h").read_text(),
            shim_map_text=(ROOT / "shims/build/shim.map").read_text(),
            reloc=json.loads((ROOT / "scripts/reloc_patchset.json").read_text()),
            tramp_text=(ROOT / "shims/src/mtramp.S").read_text())
    for r in g.reloc: g.pool(int(r["dat_offset"], 16), int(r["old"], 16), int(r["new"], 16), r["why"][:80])
    for a, reg in CART.items(): g.pool(a - BASE, 0xA05F0000 | reg, g.G1_MIRROR_P2 + (reg & 0x7FF), f"cart/G1 {reg:#x}")
    for a, reg in MAPLE.items(): g.pool(a - BASE, 0xA05F0000 | reg, g.MAPLE_MIRROR_P2 + (reg & 0xFF), f"maple {reg:#x}")
    for a, op, fn in HOOKS: g.hook(a - BASE, op, g.sym(fn), fn)
    g.ptr(0x8C0254C0 - BASE, 0x8C02AAC2, g.sym("shim_maple_service"), "maple kick")
    g.ptr(0x8C03D728 - BASE, 0x8C02AA2E, g.sym("shim_monitor_sense"), "monitor type -> video cable")
    g.ptr(0x8C0ABC68 - BASE, 0x8C03D60E, g.sym("shim_vid_init"), "display init: keep the loader's raster")
    for site, a, hw in WINDOWS:
        old = b"".join(bytes.fromhex(h)[::-1] for h in hw.split())
        g.detour(a - BASE, old, g.sym(f"shim_mb_{site}_main"), f"maple boot {site}")
        g.resume_check(site, "main", a - BASE, len(old))
    g.ptr(0x8C0658E4 - BASE, 0x8DFFF000, g.sym("shim_reboot"), "restart")
    spans = sorted((p[0], p[0] + len(p[2])) for p in g.patches)
    assert all(a[1] <= b[0] for a, b in zip(spans, spans[1:])), "two patches overlap"
    return g

if __name__ == "__main__":
    g = build(); (ROOT / "build").mkdir(exist_ok=True)
    (ROOT / "build/patch_table.h").write_text(g.emit(port_def.PATCH_PREFIX))
    print(f"patch table: {len(g.patches)} entries")
