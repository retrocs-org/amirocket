#!/usr/bin/env python3
"""Check every official Unicode emoji sequence through the actual C matcher."""
import ctypes as C
from pathlib import Path
import re, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]
class Buf(C.Structure):
    _fields_=[('data',C.c_void_p),('len',C.c_size_t),('cap',C.c_size_t),('oom',C.c_int)]
with tempfile.TemporaryDirectory(prefix='ar-emoji-test-') as tmp:
    lib=Path(tmp)/'emoji.so'
    subprocess.run(['cc','-shared','-fPIC','-O1','-std=c99','-D_DEFAULT_SOURCE','-o',str(lib),*[str(ROOT/p) for p in ['src/amiga/emoji_data.c','src/core/emoji.c','src/core/emoji_table.c','src/core/buf.c','src/core/util.c','src/core/charset.c','src/core/mdtext.c','src/posix/mem_posix.c']]],check=True)
    api=C.CDLL(str(lib))
    api.emoji_match_utf8.argtypes=[C.c_char_p,C.POINTER(C.c_size_t)]
    api.emoji_by_code.argtypes=[C.c_char_p,C.c_size_t]
    api.emoji_mark_index.argtypes=[C.c_void_p,C.c_size_t]
    api.utf8_to_latin1_ex.argtypes=[C.POINTER(Buf),C.c_char_p,C.c_int,C.c_int]
    api.buf_init.argtypes=api.buf_free.argtypes=[C.POINTER(Buf)]
    api.md_to_plain.argtypes=[C.POINTER(Buf),C.c_char_p]
    api.emoji_bitmap.argtypes=[C.c_int,C.c_int];api.emoji_bitmap.restype=C.c_void_p
    total=C.c_int.in_dll(api,'emoji_count').value
    for si,size in enumerate([8,10,12,14,16]):
        for idx in range(total):
            pixels=C.string_at(api.emoji_bitmap(idx,si),size*size)
            assert any(pixels) and max(pixels)<16,(si,idx)
    assert not api.emoji_bitmap(-1,0) and not api.emoji_bitmap(total,0)
    assert not api.emoji_bitmap(0,5)
    count=0
    for line in (ROOT/'tools/emoji/data/emoji-test.txt').read_text().splitlines():
        m=re.match(r'^([0-9A-F ]+)\s*;',line)
        if not m:continue
        raw=''.join(chr(int(x,16)) for x in m[1].split()).encode();used=C.c_size_t()
        idx=api.emoji_match_utf8(raw,C.byref(used))
        assert idx>=0 and used.value==len(raw),(line,idx,used.value)
        b=Buf();api.buf_init(C.byref(b));api.utf8_to_latin1_ex(C.byref(b),raw,0,1)
        assert b.len==3 and api.emoji_mark_index(b.data,b.len)==idx,line
        api.buf_free(C.byref(b));count+=1
    for raw in [b'hello',b'1',b'#',b'\xf0\x9f',b'\xff',b'']:
        used=C.c_size_t();assert api.emoji_match_utf8(raw,C.byref(used))<0,raw
    for code in ['saluting_face','flag-se','female-technologist','thumbsup:skin-tone-4','smiling_face_with_3_hearts']:
        raw=code.encode();assert api.emoji_by_code(raw,len(raw))>=0,code
    # Composite shortcode produces one complete emoji, followed by untouched text.
    b=Buf();api.buf_init(C.byref(b));api.md_to_plain(C.byref(b),b':thumbsup::skin-tone-4: test')
    raw=C.string_at(b.data,b.len);used=C.c_size_t();assert api.emoji_match_utf8(raw,C.byref(used))>=0
    assert raw[used.value:]==b' test',raw
    api.buf_free(C.byref(b))
    print(f'{total*5} bitmaps valid. {count} official Unicode sequences matched and rendered as one marker; shortcode and malformed-input checks passed.')
