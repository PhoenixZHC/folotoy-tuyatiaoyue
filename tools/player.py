from pathlib import Path as P
import base64,hashlib,shutil,subprocess
from dusk import scene
template=P('tools/player.html').read_text().replace('__SKY__',base64.b64encode(scene()).decode())
# First 448 bytes of an IDF-generated empty cloudpost/profile NVS v2 page.
page=bytes.fromhex(P('tools/profile-page.hex').read_text())
assert len(page)==448 and page[128:412]==bytes(284)
template=template.replace('__PROFILE_PAGE__',base64.b64encode(page).decode())
identity=hashlib.sha256()
web_elf=P('build/cloudpost-web.elf')
# The simulator needs symbols, not DWARF with private build paths.
objcopy=shutil.which('riscv32-esp-elf-objcopy')
if not objcopy:
    objcopy=subprocess.check_output(['bash','-c','source tools/env.sh && command -v riscv32-esp-elf-objcopy'],text=True).strip()
subprocess.run([objcopy,'--strip-debug','build/cloudpost.elf',web_elf],check=True)
for token,src in [('__WASM__','.work/sim/pemu_wasm.wasm'),('__BIN__','build/cloudpost-full.bin'),('__ELF__','build/cloudpost.elf')]:
    blob=P(src).read_bytes()
    # Keep the same checkpoint key for existing players of the same firmware.
    identity.update(blob)
    if token=='__ELF__':blob=web_elf.read_bytes()
    template=template.replace(token,base64.b64encode(blob).decode())
template=template.replace('__BUILD_ID__',identity.hexdigest())
notices=['.work/sim/LICENSE','.work/sim/THIRD_PARTY.md','.work/sim/licenses/esp-rom-elfs.LICENSE','.work/sim/licenses/esp-rom-elfs.NOTICE','components/board/LICENSE','components/esp_codec_dev/LICENSE','docs/Noto-CJK-copyright.txt']
template=template.replace('__NOTICES__','\n'.join(P(x).read_text().replace('-->','-- >') for x in notices))
P('dist').mkdir(exist_ok=True)
P('dist/CloudPost.html').write_text(template)
