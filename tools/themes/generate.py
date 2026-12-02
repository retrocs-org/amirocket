#!/usr/bin/env python3
"""Compile emergency fallbacks from the same shipped, editable theme files."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
order=['workbench','latte','frappe','macchiato','mocha','nord','dracula','gruvbox','solarized','kick13','classic','amirocket_dark','amber','contrast']
keys=['background','text','shine','accent','shadow','accent_text','highlight','bar_background','bar_text','bar_trim','surface','dim_text','avatar_1','avatar_2','avatar_3','avatar_4']
lines=['/* Generated from assets/themes theme files by tools/themes/generate.py */','static const Theme g_themes[]={']
for id in order:
 text=(root/'assets/themes'/(id+'.artheme')).read_text();assert text.splitlines()[0]=='AmiRocket-Theme 1'
 values=dict(line.split('=',1)for line in text.splitlines()[1:]if line)
 assert values['id']==id and len(values)==19
 rgb=[int(values[k].lstrip('#'),16)for k in keys];assert all(0<=c<=0xffffff for c in rgb)
 lines.append('{"%s","%s",%d,{%s}},'%(id,values['name'],values['mode']=='system',','.join('0x%06xUL'%c for c in rgb)))
lines+=['};']
(root/'src/amiga/builtin_themes.inc').write_text('\n'.join(lines)+'\n')
