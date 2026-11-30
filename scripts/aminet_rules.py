"""AmiRocket's Aminet metadata checks. See docs/AMINET.md for content review."""
import re
from pathlib import Path
from release_support import ReleaseError


def require(condition, message):
    if not condition:
        raise ReleaseError('Aminet: '+message)


def validate_names(archive, readme):
    for name in (archive, readme):
        require(isinstance(name,str) and 1 <= len(name) <= 30 and
                re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_.-]*',name),
                'upload names must use permitted characters and be at most 30 characters')
    require(archive == 'AmiRocket.lha' and readme == 'AmiRocket.readme',
            'use the stable, case-matched AmiRocket.lha / AmiRocket.readme pair without a version')


def validate_readme(data, version, uploader=None):
    require(isinstance(data,bytes) and data.endswith(b'\n') and b'\r' not in data,
            'ReadMe must use LF line endings and end with LF')
    try:
        text=data.decode('ascii')
    except UnicodeDecodeError:
        raise ReleaseError('Aminet: generated ReadMe must be plain ASCII') from None
    require(all(len(line)<=78 for line in text.splitlines()),'ReadMe lines must not exceed 78 characters')
    require(not any(ord(c)<32 and c!='\n' for c in text),'ReadMe contains control characters')
    header,sep,body=text.partition('\n\n')
    require(sep and body.strip(),'ReadMe needs a header, blank line and description')
    fields={}
    for line in header.splitlines():
        match=re.fullmatch(r'([A-Za-z]+):[ \t]*(\S.*)',line)
        require(match is not None,'invalid or empty ReadMe field')
        key,value=match.groups()
        require(key not in fields,'duplicate ReadMe field: '+key)
        fields[key]=value.strip()
    require(next(iter(fields),'')=='Short','Short: must be the first field')
    require({'Short','Uploader','Type','Architecture','Version'}<=fields.keys(),'missing required metadata or release version')
    short=fields['Short']
    require(1<=len(short)<=40,'Short: must contain at most 40 characters')
    require(not re.search(r'amirocket|amigaos|amiga|m68k|680\d+|\d+\.\d+',short,re.I),
            'Short: must describe the function without the filename, version or target platform')
    require(re.fullmatch(r'[^\s@<>]+@[^\s@<>]+\.[^\s@<>]+',fields['Uploader']),
            'Uploader: must contain a readable email address')
    if uploader is not None:
        require(fields['Uploader']==uploader,'Uploader: does not match the configured contact')
    require(fields['Type']=='comm/net','AmiRocket belongs in comm/net')
    require(fields['Architecture']=='m68k-amigaos >= 3.2.0','architecture must match the compiled AmigaOS target')
    require(fields['Version']==version,'ReadMe version must match the release')
    require(fields.get('Distribution') in (None,'NoCD','Aminet'),'unsupported Distribution: value')
    # This application is GPL; a restrictive Aminet-only distribution field is inappropriate.
    require('Distribution' not in fields,'do not restrict redistribution of the GPL application')
    return fields


def validate_submission(directory, manifest):
    directory=Path(directory)
    names={'AmiRocket.lha','AmiRocket.readme'}
    validate_names('AmiRocket.lha','AmiRocket.readme')
    require(directory.is_dir() and not directory.is_symlink(),'invalid submission directory')
    require({p.name for p in directory.iterdir()}==names,'submit only the archive and its matching ReadMe')
    require(set(manifest.get('aminet_files',{}))==names,'unexpected Aminet manifest inventory')
    from release_support import sha
    for name in names:
        path=directory/name
        require(path.is_file() and not path.is_symlink() and path.stat().st_size>0,'missing or linked upload: '+name)
        require(sha(path)==manifest['aminet_files'][name],'upload differs from prepared bytes: '+name)
    validate_readme((directory/'AmiRocket.readme').read_bytes(),manifest['version'],manifest['uploader'])
