#!/usr/bin/env python3
"""Prepare Aminet names/readme from the already verified release bytes."""
import argparse, os, re, shutil, sys, textwrap
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
VERSION=(ROOT/'VERSION').read_text().strip()
SHORT_DESCRIPTION='Native Rocket.Chat client'
def readme(author,uploader,archive_name):
    if not SHORT_DESCRIPTION or len(SHORT_DESCRIPTION)>40 or any(c in SHORT_DESCRIPTION for c in '\r\n'):
        raise ValueError('Aminet Short: description must be a single line of at most 40 characters')
    if any(c in author+uploader for c in '\r\n'):raise ValueError('Contacts must be single lines')
    changes=(ROOT/'CHANGELOG.md').read_text()
    section=re.search(r'^## '+re.escape(VERSION)+r'[^\n]*\n(.*?)(?=^## |\Z)',changes,re.M|re.S)
    if not section:raise ValueError('Missing changelog version')
    notes=section.group(1).replace('### ','').replace('`','').strip()
    text=f'''Short:        {SHORT_DESCRIPTION}
Author:       {author}
Uploader:     {uploader}
Type:         comm/net
Version:      {VERSION}
Architecture: m68k-amigaos >= 3.2.0
Requires:     68020+, AmigaOS 3.2, TCP/IP stack, AmiSSL 5.1+ for HTTPS

AmiRocket is a native ReAction Rocket.Chat client with multiple servers,
separate Preferences, plugins and ARexx dock integration.

INSTALLATION
Unpack {archive_name}, open the AmiRocket drawer and double-click Install.
Novice mode detects installed copies and offers Update or Uninstall. New
installs use SYS:Utilities. Advanced modes allow another drawer.
AmiRocketPrefs installs in SYS:Prefs; the manual installs in HELP:. Shared
resources use SYS:AmiRocket. Expert mode can choose other shared-data and
configuration drawers. Existing settings and custom plugins are preserved.
Launch the client from Workbench. Close the client and Preferences before updating.
Existing copies offer Update or Uninstall. Uninstall lets you keep settings
(default) or remove the shared configuration. Custom files/plugins are kept.
Read AmiRocket.guide for usage, dependencies and removal instructions.

LICENCE AND SOURCE
GPL-3.0-or-later. See LICENSE and COPYRIGHT, including third-party notices.
The Source drawer in this archive and AmiRocket-{VERSION}-source.zip provide
build scripts and tests. The plugin SDK is a separate versioned ZIP.
No personal settings or credentials are included in these archives.

LIMITS
This release uses realtime WebSocket updates with polling fallback,
Latin-1 text with readable Unicode fallbacks,
a maximum 8 MiB download size and 2 MiB encoded inline preview size.
Server permissions still apply. Teams/discussions are not implemented.
Hardware/runtime testing is separate from a successful release build.

CHANGES
{notes}
'''
    replacements={'\u2014':'-','\u2013':'-','\u2019':"'",'\u201c':'"','\u201d':'"','ö':'oe','Ö':'Oe','ä':'ae','å':'a','é':'e'}
    for a,b in replacements.items():text=text.replace(a,b)
    header,body=text.split('\n\n',1)
    body='\n'.join(textwrap.fill(line,width=78,subsequent_indent='  ' if line.startswith('- ') else '') if line else '' for line in body.splitlines())
    result=(header+'\n\n'+body+'\n').encode('ascii','strict')
    from aminet_rules import validate_readme
    if uploader:
        validate_readme(result,VERSION,uploader)
    elif archive_name=='AmiRocket.lha':
        raise ValueError('Aminet submission requires an uploader email')
    else:
        # The in-package runtime guide is not the external Aminet submission.
        result=result.replace(b'Uploader:     \n',b'')
    return result
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--author',default='AmiRocket contributors');p.add_argument('--uploader',default='');p.add_argument('--runtime-readme',type=Path);p.add_argument('--output',type=Path,default=ROOT/'outputs'/VERSION);a=p.parse_args()
    if a.runtime_readme:
        a.runtime_readme.parent.mkdir(parents=True,exist_ok=True);a.runtime_readme.write_bytes(readme(a.author,a.uploader,'AmiRocket-'+VERSION+'.lha'));return
    if not re.fullmatch(r'[^\s@<>]+@[^\s@<>]+\.[^\s@<>]+',a.uploader):p.error('Supply a valid --uploader contact for Aminet')
    sys.path.insert(0,str(ROOT/'scripts'));import release
    tool=release.Release(ROOT,release.config_read(ROOT,ROOT/'work/release-config.json'),output=a.output);tool.check()
    folder=tool.state/'aminet-manual';folder.mkdir(exist_ok=True)
    shutil.copyfile(tool.out/('AmiRocket-'+VERSION+'.lha'),folder/'AmiRocket.lha')
    (folder/'AmiRocket.readme').write_bytes(readme(a.author,a.uploader,'AmiRocket.lha'));print(folder)
if __name__=='__main__':main()
