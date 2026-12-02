#!/usr/bin/env python3
"""Validate and package a theme or extracted native plugin, without executing it."""
import argparse,re,zipfile
from pathlib import Path
COLORS=['background','text','shine','accent','shadow','accent_text','highlight','bar_background','bar_text','bar_trim','surface','dim_text','avatar_1','avatar_2','avatar_3','avatar_4']
def valid_id(value):return bool(re.fullmatch('[a-z0-9_-]{1,31}',value))
def theme(path):
 raw=path.read_bytes()
 if len(raw)>4096 or b'\0'in raw:raise ValueError('Invalid theme size/content')
 lines=[x.strip()for x in raw.decode('ascii').splitlines()if x.strip()and not x.lstrip().startswith(';')]
 if not lines or lines.pop(0)!='AmiRocket-Theme 1':raise ValueError('Unsupported theme version')
 values={}
 for line in lines:
  k,v=line.split('=',1);k=k.strip();v=v.strip()
  if k in values:raise ValueError('Duplicate theme field: '+k)
  values[k]=v
 if set(values)!=set(COLORS+['id','name','mode']):raise ValueError('Expected exactly 16 colours, id, name and mode')
 if not valid_id(values['id'])or not 1<=len(values['name'])<=63 or not all(32<=ord(c)<=126 for c in values['name'])or values['mode']not in ('system','palette'):raise ValueError('Invalid theme metadata')
 for key in COLORS:
  if not re.fullmatch('#?[0-9a-fA-F]{6}',values[key]):raise ValueError('Invalid colour: '+key)
 return values['id'],[(values['id']+'.artheme',raw)]
def plugin(path):
 raw=path.read_bytes();meta=Path(str(path)+'.meta').read_bytes()
 if not raw.startswith(b'\x00\x00\x03\xf3')or len(raw)>2*1024*1024 or len(meta)>1024:raise ValueError('Invalid Amiga module or metadata size')
 values=dict(x.split('=',1)for x in meta.decode('ascii').splitlines()if'='in x);id=values.get('id',path.stem)
 if not re.fullmatch('[a-z0-9_]{1,31}',id)or not all(values.get(k)for k in ['name','version','author','description']):raise ValueError('Invalid plugin metadata')
 return id,[(id+'.arp',raw),(id+'.arp.meta',meta)]
def main():
 p=argparse.ArgumentParser(description=__doc__);g=p.add_mutually_exclusive_group(required=True);g.add_argument('--theme',type=Path);g.add_argument('--plugin',type=Path);p.add_argument('--license',type=Path);p.add_argument('--output',type=Path);p.add_argument('--check',action='store_true');a=p.parse_args()
 id,files=theme(a.theme)if a.theme else plugin(a.plugin)
 if a.check:print('Valid extension:',id);return
 if not a.output or not a.license:p.error('Packaging requires --output and --license')
 files+=[('LICENSE',a.license.read_bytes()),('IMPORT.txt',b'Extract this package. In AmiRocketPrefs choose Appearance / Import for .artheme, or Plugins / Import for .arp with its .meta file beside it. Imported plugins start disabled. Choose Use or Save to apply your settings.\n')]
 with zipfile.ZipFile(a.output,'w',zipfile.ZIP_DEFLATED)as z:
  for name,data in files:z.writestr(id+'/'+name,data)
 print('Created',a.output)
if __name__=='__main__':
 try:main()
 except (ValueError,OSError,UnicodeError)as e:raise SystemExit(str(e))
