// Troca o icone e o nome do executavel do Electron. node icone.mjs <exe> <ico>
import fs from 'fs'; import * as R from 'resedit';
const [exe, ico] = process.argv.slice(2), E = R.NtExecutable.from(fs.readFileSync(exe)), res = R.NtExecutableResource.from(E), icones = R.Data.IconFile.from(fs.readFileSync(ico)).icons.map(i => i.data);
for (const g of R.Resource.IconGroupEntry.fromEntries(res.entries)) R.Resource.IconGroupEntry.replaceIconsForResource(res.entries, g.id, g.lang, icones);
const v = R.Resource.VersionInfo.fromEntries(res.entries)[0]; for (const l of v.getAllLanguagesForStringValues()) v.setStringValues(l, { FileDescription: 'Vida de Craque', ProductName: 'Vida de Craque', OriginalFilename: 'Vida de Craque.exe', InternalName: 'Vida de Craque', CompanyName: 'Vida de Craque', LegalCopyright: 'GPL v3' });
v.outputToResourceEntries(res.entries); res.outputResource(E); fs.writeFileSync(exe, Buffer.from(E.generate())); console.log('icone trocado');
