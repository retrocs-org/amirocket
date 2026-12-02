#!/usr/bin/env python3
"""Check every official Unicode emoji sequence through the actual C matcher."""
import ctypes as C
from pathlib import Path
import re, subprocess, tempfile, json
ROOT=Path(__file__).resolve().parents[1]
class Buf(C.Structure):
    _fields_=[('data',C.c_void_p),('len',C.c_size_t),('cap',C.c_size_t),('oom',C.c_int)]
with tempfile.TemporaryDirectory(prefix='ar-emoji-test-') as tmp:
    lib=Path(tmp)/'emoji.so'
    subprocess.run(['cc','-shared','-fPIC','-O1','-std=c99','-D_DEFAULT_SOURCE','-o',str(lib),*[str(ROOT/p) for p in ['src/amiga/emoji_data.c','src/core/emoji.c','src/core/custom_emoji.c','src/core/json.c','src/core/emoji_table.c','src/core/buf.c','src/core/util.c','src/core/charset.c','src/core/mdtext.c','src/posix/mem_posix.c']]],check=True)
    api=C.CDLL(str(lib))
    api.emoji_match_utf8.argtypes=[C.c_char_p,C.POINTER(C.c_size_t)]
    api.emoji_by_code.argtypes=[C.c_char_p,C.c_size_t]
    api.emoji_mark_index.argtypes=[C.c_void_p,C.c_size_t]
    api.utf8_to_latin1_ex.argtypes=[C.POINTER(Buf),C.c_char_p,C.c_int,C.c_int]
    api.buf_init.argtypes=api.buf_free.argtypes=[C.POINTER(Buf)]
    api.md_to_plain.argtypes=[C.POINTER(Buf),C.c_char_p]
    api.emoji_bitmap.argtypes=[C.c_int,C.c_int];api.emoji_bitmap.restype=C.c_void_p
    total=C.c_int.in_dll(api,'emoji_count').value
    class EmojiInfo(C.Structure):
        _fields_=[('cp',C.c_ulong),('code',C.c_char_p),('fallback',C.c_char_p),('utf8',C.c_char_p)]
    table=(EmojiInfo*total).in_dll(api,'emoji_table')
    for idx,entry in enumerate(table):assert api.emoji_by_code(entry.code,len(entry.code))==idx,(idx,entry.code)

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
    for code in ['metal','saluting_face','flag-se','female-technologist','thumbsup:skin-tone-4','smiling_face_with_3_hearts']:
        raw=code.encode();assert api.emoji_by_code(raw,len(raw))>=0,code
    # Composite shortcode produces one complete emoji, followed by untouched text.
    b=Buf();api.buf_init(C.byref(b));api.md_to_plain(C.byref(b),b':thumbsup::skin-tone-4: test')
    raw=C.string_at(b.data,b.len);used=C.c_size_t();assert api.emoji_match_utf8(raw,C.byref(used))>=0
    assert raw[used.value:]==b' test',raw
    api.buf_free(C.byref(b))
    unicode_count=count
    # Match the actual Rocket.Chat JoyPixels-first, Emojibase-fallback names.
    joy=json.loads((ROOT/'tools/emoji/data/joypixels.json').read_text());base=json.loads((ROOT/'tools/emoji/data/emojibase.json').read_text());rocket={}
    for hexcode in sorted(set(base)|set(joy)):
        names=joy.get(hexcode,base.get(hexcode));names=[names] if isinstance(names,str) else names
        raw=''.join(chr(int(x,16)) for x in hexcode.split('-')).encode();used=C.c_size_t();expected=api.emoji_match_utf8(raw,C.byref(used))
        if expected>=0 and used.value==len(raw):
            for name in names:rocket[name]=expected
    for name,text in re.findall(r"^\s*([a-z0-9_]+): '([^']+)'",(ROOT/'tools/emoji/data/legacyEmojioneMap.ts').read_text(),re.M):
        raw=text.encode();used=C.c_size_t();expected=api.emoji_match_utf8(raw,C.byref(used));assert expected>=0 and used.value==len(raw),name;rocket[name]=expected
    for name,expected in rocket.items():
        raw=name.encode();assert api.emoji_by_code(raw,len(raw))==expected,name
    legacy=0
    for entry in json.loads((ROOT/'tools/emoji/data/gemoji.json').read_text()):
        raw=entry['emoji'].encode();used=C.c_size_t();expected=api.emoji_match_utf8(raw,C.byref(used))
        if expected<0 or used.value!=len(raw):continue
        for alias in entry['aliases']:
            name=alias.encode();assert api.emoji_by_code(name,len(name))==rocket.get(alias,expected),alias;legacy+=1
    api.emoji_search.argtypes=[C.c_char_p,C.c_int,C.c_int,C.POINTER(C.c_int),C.c_int,C.POINTER(C.c_int)]
    api.emoji_insert_code.argtypes=[C.c_int];api.emoji_insert_code.restype=C.c_char_p
    matches=(C.c_int*48)();found=C.c_int()
    count=api.emoji_search(b'thermometer',0,0,matches,48,C.byref(found));assert count>=1 and rocket['thermometer_face'] in matches[:count]
    seen=[];offset=0
    while True:
        count=api.emoji_search(b'',0,offset,matches,48,C.byref(found));seen+=matches[:count]
        if not count:break
        offset+=count
    assert len(seen)==total and len(set(seen))==total
    for index in seen:
        code=api.emoji_insert_code(index);assert code and api.emoji_by_code(code,len(code))==index
    assert api.emoji_search(b'no_such_emoji_zzzz',0,0,matches,48,C.byref(found))==0 and found.value==0
    print(len(rocket),'Rocket.Chat-compatible names validated; paged picker search and insertions passed.')
    class CustomList(C.Structure):
        _fields_=[('items',C.c_void_p),('count',C.c_int)]
    api.custom_emoji_parse.argtypes=[C.POINTER(CustomList),C.c_char_p,C.c_size_t]
    api.custom_emoji_free.argtypes=[C.POINTER(CustomList)]
    api.emoji_use_custom.argtypes=[C.POINTER(CustomList)]
    api.emoji_resolve_code.argtypes=[C.c_char_p,C.c_size_t]
    one=CustomList();two=CustomList()
    document=json.dumps({'emojis':{'update':[{'name':'sonic-party','aliases':['party-sonic'],'extension':'gif','_updatedAt':'2026-12-02T10:00:00Z'},{'name':'../escape','extension':'png'},{'name':'bad','extension':'svg'}]}}).encode()
    assert api.custom_emoji_parse(C.byref(one),document,len(document))==0 and one.count==1
    api.emoji_use_custom(C.byref(one));assert api.emoji_resolve_code(b'party-sonic',11)==8192
    assert api.emoji_search(b'party-sonic',10,0,matches,48,C.byref(found))==1 and matches[0]==8192
    for text in [b':sonic-party:',b':party-sonic:']:
        plain=Buf();marked=Buf();api.buf_init(C.byref(plain));api.buf_init(C.byref(marked))
        api.md_to_plain(C.byref(plain),text);raw=C.string_at(plain.data,plain.len)
        api.utf8_to_latin1_ex(C.byref(marked),raw,0,1)
        assert marked.len==3 and api.emoji_mark_index(marked.data,marked.len)==8192
        api.buf_free(C.byref(plain));api.buf_free(C.byref(marked))
    many=CustomList();document=json.dumps({'emojis':{'update':[{'name':'custom_'+str(i),'extension':'png'} for i in range(300)]}}).encode()
    assert api.custom_emoji_parse(C.byref(many),document,len(document))==0 and many.count==300
    api.emoji_use_custom(C.byref(many));assert api.emoji_search(b'',10,288,matches,48,C.byref(found))==12 and found.value==300
    assert matches[11]==8192+299
    too_many=json.dumps({'emojis':{'update':[{'name':'e'+str(i),'extension':'png'} for i in range(8193)]}}).encode()
    assert api.custom_emoji_parse(C.byref(many),too_many,len(too_many))<0 and many.count==300
    api.emoji_use_custom(C.byref(one));api.custom_emoji_free(C.byref(many))
    assert api.custom_emoji_parse(C.byref(one),b'{}',2)<0 and one.count==1
    api.emoji_use_custom(C.byref(two));assert api.emoji_resolve_code(b'sonic-party',11)<0
    api.emoji_use_custom(C.byref(one));assert api.emoji_resolve_code(b'sonic-party',11)==8192
    empty=b'{"emojis":{"update":[],"remove":[]}}';assert api.custom_emoji_parse(C.byref(one),empty,len(empty))==0 and one.count==0
    api.emoji_use_custom(None);api.custom_emoji_free(C.byref(one));api.custom_emoji_free(C.byref(two))
    print(f'{legacy} legacy aliases validated; custom catalogue, message markers, aliases, removals and workspace isolation passed.')
    print(f'{total*5} bitmaps valid. {unicode_count} official Unicode sequences matched and rendered as one marker; shortcode and malformed-input checks passed.')
