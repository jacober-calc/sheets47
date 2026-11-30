#!/usr/bin/env python3
"""Build and verify the user-facing /pkg directory and versioned release ZIP.

Requires current successful qualification. Retains media captures and package
files; never downloads, publishes, deletes files, or changes a calculator.
"""
from pathlib import Path
import hashlib
import json
import re
import struct
import subprocess
import textwrap
import zipfile
from prepare_release import current_build

ROOT=Path(__file__).resolve().parents[1]
PKG=ROOT/'pkg'
VERSION='0.1.0'
BINARY=ROOT/'dist/sheets47-0.1.0/sheets47.pg5'
ARCHIVE=ROOT/f'dist/Sheets47-{VERSION}.zip'
LICENSES={
    'spreader.txt':'third_party/spreader/LICENSE',
    'spreader-acknowledgments.txt':'third_party/spreader/Acknowledgments.md',
    'bison-parser-notice.txt':'third_party/spreader/PARSER-NOTICE.txt',
    'sys_string.txt':'third_party/sys_string/LICENSE',
    'sys_string-additional.txt':'third_party/sys_string/ADDITIONAL-NOTICES.txt',
    'intrusive_shared_ptr.txt':'third_party/intrusive_shared_ptr/LICENSE.txt',
    'intrusive_shared_ptr-additional.txt':'third_party/intrusive_shared_ptr/ADDITIONAL-NOTICES.txt',
    'dmcp5.txt':'third_party/dmcp5/LICENSE',
    'dmcp5-qr-interface.txt':'third_party/dmcp5/QR-NOTICE.txt',
    'arm-runtime.txt':'third_party/arm-runtime/LICENSES.txt',
    'document-fonts.txt':'third_party/document-fonts/LICENSES.txt',
}
NOTICE='''SHEETS47 0.1.0 - COPYRIGHT AND THIRD-PARTY NOTICES
================================================

Copyright (c) 2026 Eric James. Original application code,
graphics, and documentation are MIT licensed; see LICENSE.txt.
Incorporated components retain their respective terms:

Spreader - Eugene Gershnik, 2022; BSD-3-Clause.
  licenses/spreader.txt
Ryu & Ryu Printf adaptations - Ulf Adams, 2018;
  Boost Software License 1.0, as selected by Spreader.
The Map Macro - William Swanson, 2012; public-domain dedication.
  licenses/spreader-acknowledgments.txt (both notices, complete)
sys_string - Eugene Gershnik, 2020-2023; BSD-3-Clause.
  licenses/sys_string.txt
UTF-8 decoder portions - Bjoern Hoehrmann, 2008-2010; MIT.
  licenses/sys_string-additional.txt (original notices)
intrusive_shared_ptr - Eugene Gershnik, 2004 and 2023; MIT.
  licenses/intrusive_shared_ptr.txt
  licenses/intrusive_shared_ptr-additional.txt
DMCP5 SDK - SwissMicros, 2015-2025; BSD-3-Clause and NOMAS.
  licenses/dmcp5.txt
QR interface header retained with the SDK - Richard Moore and
  Project Nayuki, 2017; MIT. No QR feature is supplied by Sheets47.
  licenses/dmcp5-qr-interface.txt
Generated Bison parser skeleton - Free Software Foundation;
  GPL-3.0-or-later with the Bison parser exception.
  licenses/bison-parser-notice.txt
  GPL text is also included in licenses/arm-runtime.txt.
Selected GCC/libstdc++/libgcc/newlib runtime portions - their
  respective authors; runtime exceptions and individual terms.
  licenses/arm-runtime.txt
Document font subsets in the PDF guide - Liberation Sans:
  Google/Red Hat, SIL Open Font License 1.1. DejaVu Sans Mono:
  Bitstream Vera permission notice; DejaVu changes public domain.
  licenses/document-fonts.txt

The complete supplied runtime notice bundle includes terms for
components beyond the selected portions in this application.
Its inclusion does not mean that every listed component is
incorporated into Sheets47. The parser and runtime exceptions
are retained; independently written material retains its license.

Source revisions, original notices, and local patch records are
available in the project source distribution at:
https://github.com/jacober-calc/sheets47

Screenshots reproduce the original application display. Release
layouts are original Sheets47 material. No calculator firmware,
manufacturer artwork, or calculator font package is included.

Sheets47 is independent and is not manufacturer supported.
SwissMicros and DM32 identify their respective products/owners.
The original SDK NOMAS statement is included without alteration.
'''

def digest(data):return hashlib.sha256(data).hexdigest()

def functions():
    source=(ROOT/'src/engine/functions.hpp').read_text()
    categories=re.search(r'FunctionCategories\[\]=\{(.*?)\};',source,re.S).group(1)
    titles=json.loads('['+categories+']')
    ids=re.search(r'enum class FunctionCategory \{(.*?)\}',source).group(1).replace(' ','').split(',')
    decode=lambda s:json.loads('"'+s+'"')
    quoted=r'((?:[^"\\]|\\.)*)'
    pattern=r'\{"'+quoted+r'",FunctionCategory::(\w+),"'+quoted+r'","'+quoted+r'"\}'
    entries=[(decode(name),category,decode(signature),decode(hint)) for name,category,signature,hint in re.findall(pattern,source)]
    if len(entries)!=107 or len(set(e[0] for e in entries))!=107:raise ValueError('Catalog extraction incomplete')
    lines=['SHEETS47 0.1.0 - FUNCTION REFERENCE','='*60,'',
           '107 function names in eight categories; compatibility aliases',
           'are included in the count. Open FORM, FUNC, select a category,',
           'then a function. ENTER inserts the name and parentheses.', '',
           'Use commas between arguments and double quotes around text.',
           'In signatures, [argument] is optional; ... means more arguments.',
           'Do not type the brackets or ellipsis. Names ignore letter case.', '',
           'Angles use radians; RADIANS and DEGREES convert explicitly.',
           'ATAN2(x,y) uses spreadsheet x,y argument order. LOG defaults',
           'to base 10; LN is the natural logarithm. Dates use an 1899-12-30',
           'serial origin; times are fractions of a day. NOW and TODAY',
           'read the clock when the worksheet calculates; they do not tick',
           'while idle. Multi-cell results must fit in the working limits.', '',
           'References are bounded to A1:Z256. Common errors include',
           '#DIV/0! (division by zero), #NUM! (domain or overflow), #REF!',
           '(invalid reference), and #SPILL! (occupied result range).','']
    for category,title in zip(ids,titles):
        group=[e for e in entries if e[1]==category]
        lines += [title.upper()+f' ({len(group)})','-'*60,'']
        for name,_,signature,hint in group:
            lines += [signature]+textwrap.wrap(hint,width=66,initial_indent='    ',subsequent_indent='    ')+['']
    return '\n'.join(lines)+'\n'

def main():
    for mode in ['host','host-sanitize','device']:current_build(mode)
    qualification=json.loads((ROOT/'docs/validation/0.1.0.json').read_text())
    binary=BINARY.read_bytes();program_hash=digest(binary)
    if qualification['program_sha256']!=program_hash or qualification['pg5dock']['status']!='passed':
        raise ValueError('Current program is not qualified')
    if qualification['pg5dock']['program_sha256']!=program_hash:raise ValueError('ARM qualification mismatch')
    if len(binary)<84 or hashlib.sha1(binary[:-20]).digest()!=binary[-20:]:raise ValueError('PG5 checksum mismatch')
    if struct.unpack_from('<I',binary,60)[0]!=0x32334d44 or binary[44:60].split(b'\0')[0].decode()!=VERSION:
        raise ValueError('Wrong program target/version')
    subprocess.run(['python3','-B','tools/release_media.py'],cwd=ROOT,check=True)
    files={
        'SHEETS47.pg5':binary,
        'README.txt':(ROOT/'docs/release/README.txt').read_bytes(),
        'Sheets47-Operating-Guide.pdf':(ROOT/'docs/media/Sheets47-Operating-Guide.pdf').read_bytes(),
        'FUNCTIONS.txt':functions().encode('ascii'),
        'LICENSE.txt':(ROOT/'LICENSE').read_bytes(),
        'THIRD-PARTY-NOTICES.txt':NOTICE.encode('ascii'),
    }
    for name,source in LICENSES.items():files['licenses/'+name]=(ROOT/source).read_bytes()
    for path in sorted((ROOT/'docs/media/screenshots').glob('*.png')):files['screenshots/'+path.name]=path.read_bytes()
    for name in ['sheets47-cover.png','sheets47-workflow.png']:files['media/'+name]=(ROOT/'docs/media'/name).read_bytes()
    if len([n for n in files if n.startswith('screenshots/')])!=6:raise ValueError('Expected six introductory screenshots')
    # Every item except this self-referential checksum list receives an SHA-256.
    sums=''.join(digest(data)+'  '+name+'\n' for name,data in sorted(files.items()))
    files['SHA256SUMS.txt']=sums.encode('ascii')
    PKG.mkdir(exist_ok=True)
    actual={str(p.relative_to(PKG)) for p in PKG.rglob('*') if p.is_file()}
    if actual-set(files):raise ValueError('Unexpected files retained in pkg: '+repr(sorted(actual-set(files))))
    for name,data in files.items():
        path=PKG/name;path.parent.mkdir(parents=True,exist_ok=True)
        if path.is_symlink():raise ValueError('Package path is a symlink: '+name)
        path.write_bytes(data)
    # Reject development prose in the reader-facing introductory documents.
    for name in ['README.md','docs/release/README.txt']:
        content=(ROOT/name).read_text()
        if re.search(r'\b(?:brainbox|codex|chatgpt|openai|AI|agent|PG5Dock|toolchain)\b',content,re.I):
            raise ValueError('Non-product wording in '+name)
    # All local links in the repository README must resolve in this checkout.
    for target in re.findall(r'\]\(([^)]+)\)',(ROOT/'README.md').read_text()):
        if '://' not in target and not target.startswith('#') and not (ROOT/target.split('#')[0]).is_file():
            raise ValueError('Broken README link: '+target)
    ARCHIVE.parent.mkdir(exist_ok=True)
    prefix='Sheets47-'+VERSION+'/'
    with zipfile.ZipFile(ARCHIVE,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as archive:
        for name,data in sorted(files.items()):
            info=zipfile.ZipInfo(prefix+name,date_time=(2026,11,30,0,0,0))
            info.create_system=3;info.external_attr=0o100644<<16;info.compress_type=zipfile.ZIP_DEFLATED
            archive.writestr(info,data)
    with zipfile.ZipFile(ARCHIVE) as archive:
        if archive.testzip() is not None:raise ValueError('ZIP checksum error')
        if set(archive.namelist())!={prefix+n for n in files}:raise ValueError('ZIP contents differ from complete pkg')
        for name,data in files.items():
            if archive.read(prefix+name)!=(PKG/name).read_bytes() or (PKG/name).read_bytes()!=data:
                raise ValueError('Archive/directory mismatch: '+name)
    if (PKG/'SHEETS47.pg5').read_bytes()!=binary:raise ValueError('Program copy changed')
    (ARCHIVE.with_suffix('.zip.sha256')).write_text(digest(ARCHIVE.read_bytes())+'  '+ARCHIVE.name+'\n')
    report={'version':VERSION,'status':'passed','files':len(files),'program_sha256':program_hash,
            'zip_sha256':digest(ARCHIVE.read_bytes()),'zip_bytes':ARCHIVE.stat().st_size,
            'zip':str(ARCHIVE.relative_to(ROOT)),'directory':'pkg','complete_directory_matches_zip':True,
            'scope':'Package integrity, catalog completeness, licenses, README links, qualified program identity; no hardware claim'}
    (ROOT/'build/release-package.json').write_text(json.dumps(report,indent=2)+'\n')
    print('PASS release package:',len(files),'files;',ARCHIVE.relative_to(ROOT),ARCHIVE.stat().st_size,'bytes')
    print('Program SHA-256:',program_hash)

if __name__=='__main__':main()
