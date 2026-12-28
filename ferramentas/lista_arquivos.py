#!/usr/bin/env python3
"""Refaz platform/android/asset_list.hpp a partir da pasta de arquivos do jogo. Rode sempre que mudar algo em assets."""
import hashlib, pathlib
raiz = pathlib.Path(__file__).resolve().parent.parent
a = raiz / 'platform/android/app/src/main/assets'
arq = sorted(p for p in a.rglob('*') if p.is_file())
dirs = sorted(p for p in a.rglob('*') if p.is_dir())
h = hashlib.sha1()
for p in arq: h.update(str(p.relative_to(a)).encode()); h.update(p.read_bytes())
def lista(n, l): return f'static const char* {n}[] = {{\n' + ''.join(f'  "{p.relative_to(a).as_posix()}",\n' for p in l) + '  nullptr\n};\n'
(raiz / 'platform/android/asset_list.hpp').write_text('// Gerado por ferramentas/lista_arquivos.py\n#pragma once\n\n' + f'static const char* asset_version = "{h.hexdigest()[:16]}";\n\n' + lista('asset_dirs', dirs) + '\n' + lista('asset_files', arq))
print(len(arq), 'arquivos')
