"""Every control the game knows, by its hash, into src/controls.hpp.

    python tools/gen_controls.py <the game's exe> src/controls.hpp

The menu switches all of them off while it is open. Naming them one by one missed the punches, the shove and the grapple
(0.7.3: a click in the menu hit whoever stood next to her). The exe holds the hashes as one run of numbers; it is found by
two names that sit side by side in it, so this works on another build too.
"""
import mmap, struct, sys


def joaat(s):
    h = 0
    for c in s.lower().encode():
        h = (h + c) & 0xFFFFFFFF
        h = (h + (h << 10)) & 0xFFFFFFFF
        h ^= h >> 6
    h = (h + (h << 3)) & 0xFFFFFFFF
    h ^= h >> 11
    return (h + (h << 15)) & 0xFFFFFFFF


def main(exe, out):
    with open(exe, "rb") as f:
        m = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        at = m.find(struct.pack("<II", joaat("input_sprint"), joaat("input_jump")))
        if at < 0:
            sys.exit("the run of control hashes was not found in this exe")
        u = lambda o: struct.unpack_from("<I", m, o)[0]
        a = b = at
        while u(a - 4) >= 0x10000:
            a -= 4
        while u(b + 4) >= 0x10000:
            b += 4
        all_ = [u(o) for o in range(a, b + 4, 4)]
    must = ["input_attack", "input_melee_attack", "input_melee_attack_light", "input_melee_attack_heavy", "input_melee_grapple", "input_shove", "input_map"]
    missing = [n for n in must if joaat(n) not in all_]
    if missing or len(set(all_)) != len(all_) or not 400 < len(all_) < 2000:
        sys.exit("this does not look like the list: %d entries, missing %s" % (len(all_), missing))
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Every control the game knows, by its hash (tools/gen_controls.py; game build 1.0.2.1). All are off while the menu is open.\n")
        f.write("// SPDX-License-Identifier: GPL-3.0-or-later\n#pragma once\n#include <cstdint>\nnamespace controls {\n")
        f.write("inline constexpr uint32_t ALL[%d] = {\n" % len(all_))
        for i in range(0, len(all_), 12):
            f.write("    " + ",".join("0x%08x" % h for h in all_[i:i + 12]) + ",\n")
        f.write("};\n}  // namespace controls\n")
    print(len(all_), "controls")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
