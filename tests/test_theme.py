#!/usr/bin/env python3
"""Theme format roundtrips and packaging checks without native UI dependencies."""
from pathlib import Path
import ctypes as C,subprocess,tempfile,zipfile,sys
ROOT=Path(__file__).resolve().parents[1]
class Theme(C.Structure):_fields_=[('id',C.c_char*32),('name',C.c_char*64),('system',C.c_int),('rgb',C.c_ulong*16)]
class Buf(C.Structure):_fields_=[('data',C.c_void_p),('len',C.c_size_t),('cap',C.c_size_t),('oom',C.c_int)]
with tempfile.TemporaryDirectory(prefix='ar-theme-test-')as directory:
 lib=Path(directory)/'theme.so';subprocess.run(['cc','-shared','-fPIC','-O1','-std=c99','-D_DEFAULT_SOURCE','-o',str(lib),*[str(ROOT/p)for p in ['src/core/theme_format.c','src/core/buf.c','src/core/util.c','src/posix/mem_posix.c']]],check=True)
 api=C.CDLL(str(lib));api.ar_theme_parse.argtypes=[C.POINTER(Theme),C.c_char_p,C.c_size_t,C.c_char_p,C.c_size_t];api.ar_theme_write.argtypes=[C.POINTER(Theme),C.POINTER(Buf)];api.buf_init.argtypes=api.buf_free.argtypes=[C.POINTER(Buf)]
 ids=[]
 for path in sorted((ROOT/'assets/themes').glob('*.artheme')):
  raw=path.read_bytes();theme=Theme();error=C.create_string_buffer(192);assert api.ar_theme_parse(C.byref(theme),raw,len(raw),error,len(error))==0,(path,error.value);ids.append(theme.id)
  b=Buf();api.buf_init(C.byref(b));assert api.ar_theme_write(C.byref(theme),C.byref(b))==0;again=Theme();data=C.string_at(b.data,b.len);assert api.ar_theme_parse(C.byref(again),data,len(data),error,len(error))==0
  assert theme.id==again.id and theme.name==again.name and list(theme.rgb)==list(again.rgb);api.buf_free(C.byref(b))
 assert len(ids)==len(set(ids))==14 and b'classic'in ids and b'workbench'in ids
 source=(ROOT/'assets/themes/classic.artheme').read_bytes()
 bad=[source.replace(b'AmiRocket-Theme 1',b'AmiRocket-Theme 2'),source+b'background=#000000\n',source.replace(b'id=classic',b'id=../escape'),source.replace(b'AAAAAA',b'GGGGGG'),source.replace(b'background=#AAAAAA\n',b''),source+b'unknown=1\n',source+b'\0',b'x'*4097]
 for raw in bad:
  out=Theme();error=C.create_string_buffer(192);assert api.ar_theme_parse(C.byref(out),raw,len(raw),error,len(error))<0 and error.value
 archive=Path(directory)/'theme.zip';subprocess.run([sys.executable,str(ROOT/'sdk/tools/package-extension.py'),'--theme',str(ROOT/'sdk/themes/example.artheme'),'--license',str(ROOT/'LICENSE'),'--output',str(archive)],check=True,stdout=subprocess.DEVNULL)
 with zipfile.ZipFile(archive)as z:assert set(z.namelist())=={'my_classic/my_classic.artheme','my_classic/LICENSE','my_classic/IMPORT.txt'}
print('14 theme roundtrips, invalid input rejection and SDK package checks passed.')
