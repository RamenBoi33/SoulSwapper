# Run on what gen_skin.py made: takes the areolas and the marks (burns, warts, rashes...) out of the lists of freckles.
# split_spots.py <gen_skin output> <src/skin_tables.hpp>, from the folder above tools (reads tools/presets.json)
import re,json,sys
R={r['h']:r for r in json.load(open('tools/presets.json'))}
KIND={'4c4f8c82':'Scabs','9e206e7d':'Scabs','37d93833':'Pimples','62b7eff3':'Pimples','8183218b':'Pimples','c8c8b1d5':'Pimples','4a449103':'Peeling skin','c5a5b815':'Peeling skin',
'0c03bfd0':'Patchy rash','76014c4f':'Red skin','b1ab96db':'Red skin','e83b4e70':'Red skin','cb7f28e3':'Red skin','c0afc528':'Pale patches','3d8a5b06':'Pale patches','06279509':'Pale patches','0d5f3825':'Pale mottling',
'f7882086':'Bumps','1212cab3':'Bumps','c03580a7':'Burn','8cc77021':'Cracked skin','45ca4221':'Sores','847ebd56':'Hands, pale','6a1868b9':'Hands, tint','7c1dc78e':'Hands, spots'}
FRECK={'8aabcb80','f2da7043','1cffbaa8','f9a66569','b1ab96db','e83b4e70','cb7f28e3'}  # the last three: pictures of a whole face or body; what the game's own people have as freckles
KIND={k:v for k,v in KIND.items() if k not in FRECK}
o=open(sys.argv[1],encoding='utf-8',newline='').read(); nl='\r\n' if '\r\n' in o else '\n'; t=o
f=lambda n,v:'inline constexpr uint32_t %s[%d] = {%s};'%(n,len(v),', '.join(v))
# Each look of the areolas is there four times, at four heights (the layer's offset, 0x44 of its record, which presets.json has not).
# The game's outfits have these with their nipple pieces; the others miss the nipples.
AT='edfdc91f 184a1db7 199b2059 38f91c72 43543128 4710fb44 961f56bd b8d09c1b e73978ec'.split()
look=lambda i:(R[i[2:]]['layers'][0]['tex'],R[i[2:]]['layers'][0]['d'],R[i[2:]]['layers'][0]['bl'])
# Only the marks the game has on a piece for a person to wear: the others were never seen on anyone but faintly, and look wrong alone.
WORN={l for s in json.load(open('tools/items.json')).values() for x in s.values() for l in x['props'].get('37192355',[])}
names=sorted({KIND[r['layers'][0]['tex'][0][:8]] for h,r in R.items() if h in WORN and r['layers'] and r['layers'][0]['slot']>=15 and r['layers'][0]['tex'][0][:8] in KIND}); of={}; marks=[]
for z in '012':
    m=re.search(r'inline constexpr uint32_t SPOT_%s\[\d+\] = \{(.*?)\};'%z,o); ids=[x.strip() for x in m[1].split(',')]
    ar=[i for i in ids if R[i[2:]]['layers'][0]['mask'].startswith('b8d0ce11')]
    if ar: area=ar
    first=lambda i:R[i[2:]]['layers'][0]['tex'][0][:8]
    sp=[i for i in ids if i not in ar and first(i) in FRECK]; mk=[i for i in ids if i not in ar and i not in sp and i[2:] in WORN]
    for i in mk: of[i]=names.index(KIND[first(i)])
    mk.sort(key=lambda i:of[i]); t=t.replace(m[0],f('SPOT_'+z,sp)); mk and marks.append(f('MARK_'+z,mk)); print(z,len(ids),'=',len(sp),len(mk),len(ar))
i=t.index('// the all-over blotch')
t=t[:i]+'// marks and conditions of the skin, by what their textures look like (the game has numbers for them, no names); none for the legs'+nl+nl.join(marks)+nl+'inline constexpr const char* MARK_KINDS[%d] = {%s};'%(len(names),', '.join('"%s"'%n for n in names))+nl+'struct MarkKind {'+nl+'    uint32_t layer;'+nl+'    uint8_t kind;'+nl+'};'+nl+'inline constexpr MarkKind MARK_KIND[%d] = {%s};'%(len(of),', '.join('{%s, %d}'%(i,of[i]) for i in sorted(of)))+nl+'// the layers of the areolas: one mask that nothing else has'+nl+f('AREOLA_1',['0x'+a for a in sorted(AT)])+nl+'// the same looks drawn higher or lower on the chest, and the one of the list each is a copy of: they miss the nipple pieces'+nl+'struct Moved { uint32_t layer, at; };'+nl+'inline constexpr Moved AREOLA_MOVED[%d] = {'%(len(area)-len(AT))+', '.join('{%s, 0x%s}'%(i,next(a for a in AT if look('0x'+a)==look(i))) for i in area if i[2:] not in AT)+'};'+nl+t[i:]
t=t.replace('// MADE BY tools/gen_skin.py from','// MADE BY tools/gen_skin.py and tools/split_spots.py from')
open(sys.argv[2],'w',encoding='utf-8',newline='').write(t); print(names)
