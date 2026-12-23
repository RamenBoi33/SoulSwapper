# Makes src/skin_tables.hpp: the game's own skin layers that only tint (tans, flushes) or only spot (freckles, moles) the skin,
# by body zone. From a dump of the game's layer table (presets.json) and of which piece carries which layer (items.json).
# Layers that pieces of Modmee's BARE_LAYERS and PUBIC lists carry are left out.
import json, re, sys, collections
dump, items, modmee, out = sys.argv[1:5]
R = json.load(open(dump)); I = json.load(open(items))['0']
def grp(s): return 0 if s == 0 else 1 if s < 4 else 2 if s < 8 else 3 if s < 12 else 4 if s < 15 else 5 if s < 19 else 6 if s < 23 else 7 if s == 23 else 8 if s < 28 else 9
src = open(modmee, encoding='utf-8', errors='replace').read()
def arr(n):
    m = re.search(r'\b' + n + r'\[\d*\]\s*=\s*\{(.*?)\};', src, re.S)
    return {int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{8})', re.sub(r'//.*', '', m.group(1)))} if m else None
bare, pubic = arr('BARE_LAYERS'), arr('PUBIC')
assert bare and pubic, 'lists not found'
no = set(); seen = collections.Counter()
for h, it in I.items():
    for x in it['props'].get('37192355', []):
        seen[x] += 1
        if int(h, 16) in bare or int(h, 16) in pubic: no.add(x)
# Not a freckle: the game's all-over blotch pattern (one texture tiled 23 times over a zone, at 30 %). Some spawns of a
# person get it by chance; on Lucia it came out as dense dots over the whole face and upper body (0.7.4).
BLOTCH = 'ede5a6598d7a0ebe'
kinds = {'TAN': [[], [], []], 'FLUSH': [[], [], []], 'SPOT': [[], [], []]}
blotch = sorted(r['h'] for r in R if r['layers'] and any(l['tex'][0] == BLOTCH for l in r['layers']))
for r in R:
    L = r['layers']; z = r['zone']
    if z > 2 or not L or r['h'] in no: continue
    g = {grp(l['slot']) for l in L}
    pig = any(l['d'][0] != 0 or l['d'][1] != 0 for l in L)
    if g == {4}: kinds['TAN' if pig else 'FLUSH'][z].append(r['h'])
    elif g == {5} and any(any(l['d']) for l in L) and not any(l['tex'][0] == BLOTCH for l in L): kinds['SPOT'][z].append(r['h'])
with open(out, 'w', newline='\n') as f:
    f.write('// MADE BY tools/gen_skin.py from the game\'s own table of skin layers (1.0.2.1). Do not edit by hand.\n// Layers that only tint the skin (tans, flushes) or only spot it (freckles, moles), by body zone: head, upper, lower.\n// The commonest first. SPDX-License-Identifier: GPL-3.0-or-later\n#pragma once\n#include <cstdint>\nnamespace skin_tables {\n')
    for k, zs in kinds.items():
        for z in range(3):
            v = sorted(zs[z], key=lambda h: (-seen[h], h))
            f.write('inline constexpr uint32_t %s_%d[%d] = {%s};\n' % (k, z, len(v), ', '.join('0x' + h for h in v)))
        print(k, [len(x) for x in zs])
    f.write('// the all-over blotch pattern: never put on Lucia, not as a freckle and not as a person\'s own\ninline constexpr uint32_t BLOTCH[%d] = {%s};\n' % (len(blotch), ', '.join('0x' + h for h in blotch)))
    f.write('}  // namespace skin_tables\n')
print('left out', len(no), sorted(no)[:20])
