from pathlib import Path
import base64,json,shutil,sys,re
root=Path(__file__).resolve().parents[1]
work=Path(sys.argv[1])
rom=(work/'usagi.gbc').read_bytes()
assert len(rom)==262144 and rom[0x147]==0x19 and rom[0x143]&128
assert -(sum(rom[0x134:0x14d])+25)&255==rom[0x14d]
assert (sum(rom)-sum(rom[0x14e:0x150]))&65535==int.from_bytes(rom[0x14e:0x150],'big')
shutil.copy2(work/'usagi.gbc',root/'usagi.gbc')
symbols=dict((s,int(a,16)) for a,s in re.findall(r'([0-9A-Fa-f]{8})\s+_(\w+)',(work/'usagi.map').read_text()))
fields='phase level job orders hearts step player lane kind goal keypos has_key pattern length preview beat needle zone half fallen sauce seasoned age wall_mask'.split()
symbols={k:symbols[k] for k in fields if k in symbols}
def b64(data):return base64.b64encode(data).decode()
(root/'emulator/payload.js').write_text('const cartridge='+json.dumps(b64(rom))+';\nconst binary='+json.dumps(b64((root/'emulator/binjgb.wasm').read_bytes()))+';\nconst symbols='+json.dumps(symbols)+';\n')
