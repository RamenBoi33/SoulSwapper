# Makes src/skin_pieces.hpp: which piece carries which of the layers of src/skin_tables.hpp (a woman's freckle and tan
# pieces, so that her skin can be shown in the menu's pickers and worn on another body). From the items.json dump.
import json, re, sys
items, tables, out = sys.argv[1:4]
I = json.load(open(items))['0']
known = {int(x, 16) for x in re.findall(r'0x([0-9a-f]{8})', open(tables).read())}
rows = []
for h, it in I.items():
    ls = [int(x, 16) for x in it['props'].get('37192355', []) if int(x, 16) in known]
    for l in sorted(set(ls)):
        rows.append((int(h, 16), l))
rows.sort()
with open(out, 'w', newline='\n') as f:
    f.write('// MADE BY tools/gen_skin_pieces.py from the game\'s own list of pieces (1.0.2.1). Do not edit by hand.\n// A piece and one tan, flush or freckle layer of skin_tables.hpp that it carries, by piece.\n// SPDX-License-Identifier: GPL-3.0-or-later\n#pragma once\n#include <cstdint>\nnamespace skin_tables {\nstruct Carried { uint32_t piece, layer; };\n')
    f.write('inline constexpr Carried CARRIED[%d] = {\n' % len(rows))
    for i in range(0, len(rows), 6):
        f.write('    ' + ' '.join('{0x%08x, 0x%08x},' % r for r in rows[i:i + 6]) + '\n')
    f.write('};\n// The layer a piece carries; 0: none of the lists\'.\nconstexpr uint32_t carried_by(uint32_t piece)\n{\n    int a = 0, b = %d;\n    while (a < b) {\n        const int m = (a + b) / 2;\n        if (CARRIED[m].piece < piece)\n            a = m + 1;\n        else\n            b = m;\n    }\n    return a < %d && CARRIED[a].piece == piece ? CARRIED[a].layer : 0;\n}\n}  // namespace skin_tables\n' % (len(rows), len(rows)))
print(len(rows), 'rows,', len({r[0] for r in rows}), 'pieces')
