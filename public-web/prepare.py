#!/usr/bin/env python3
"""Build the PHP website; downloads are resolved from GitHub at request time."""
from datetime import datetime, timezone
import argparse
import hashlib
import json
import subprocess
import re
import shutil
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
PAGES = ("index.php", "help.php", "releases.php", "compatibility.php", "verify.php", "known-issues.php", "site-info.php", "screenshots.php", "source.php", "manual.php")

class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []
        self.ids = set()
    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if 'id' in attrs:
            if attrs['id'] in self.ids:
                raise ValueError('Duplicate HTML id: ' + attrs['id'])
            self.ids.add(attrs['id'])
        for name in ('href', 'src'):
            if attrs.get(name):
                self.links.append(attrs[name])

def build():
    out = HERE / 'dist'
    if out.exists():
        shutil.rmtree(out)
    out.mkdir()
    for name in ('styles.css', 'app.js', 'changelog.md'):
        shutil.copy2(HERE / name, out / name)
    shutil.copytree(HERE / 'assets', out / 'assets', dirs_exist_ok=True)
    for page in PAGES:
        shutil.copy2(HERE / page, out / page)
    (out / 'release.json').unlink(missing_ok=True)
    # Remove old generated local downloads: GitHub is the sole download source.
    if (out / 'downloads').exists():
        shutil.rmtree(out / 'downloads')
    for folder in ('includes', 'licenses'):
        shutil.copytree(HERE / folder, out / folder, dirs_exist_ok=True)
    shutil.copy2(HERE / 'releases.json', out / 'releases.json')
    (out / 'index.html').unlink(missing_ok=True)
    (out / 'docs').mkdir(exist_ok=True)
    for dest, source in {
        'sdk.md': 'sdk/README.md', 'AmiRocket.guide': 'docs/AmiRocket.guide',
        'changelog.md': 'CHANGELOG.md', 'releasing.md': 'docs/RELEASING.md', 'LICENSE': 'LICENSE',
        'KNOWN-ISSUES.md': 'docs/KNOWN-ISSUES.md',
        'testing/VALIDATION-SUMMARY.md': 'docs/testing/VALIDATION-SUMMARY.md',
        'testing/HARDWARE-RESULTS.md': 'docs/testing/HARDWARE-RESULTS.md',
        'testing/REAL-HARDWARE.md': 'docs/testing/REAL-HARDWARE.md',
        'REALTIME-VALIDATION.md': 'docs/REALTIME-VALIDATION.md'
    }.items():
        (out / 'docs' / dest).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / source, out / 'docs' / dest)
    # Include SDK linked headers/scripts so its relative documentation links work.
    for folder in ('include', 'examples'):
        if (ROOT / 'sdk' / folder).exists():
            shutil.copytree(ROOT / 'sdk' / folder, out / 'docs' / folder, dirs_exist_ok=True)
    # A content revision identifies the complete prepared public file set.
    files = {p.relative_to(out).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
             for p in sorted(out.rglob('*')) if p.is_file()}
    revision = hashlib.sha256(json.dumps(files, separators=(',', ':'), ensure_ascii=False).encode()).hexdigest()
    (out / 'site.json').write_text(json.dumps({'schema': 1, 'revision': revision,
        'prepared_at': datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
        'files': files}, indent=2) + '\n')
    pages = {}
    for page in PAGES:
        rendered = subprocess.run(['php', str(out / page)], check=True, capture_output=True, text=True).stdout
        if '<?php' in rendered or '<?= ' in rendered:
            raise ValueError('Unrendered PHP in page output: ' + page)
        parser = Links()
        parser.feed(rendered)
        pages[page] = parser
    count = 0
    for page, parser in pages.items():
        count += len(parser.links)
        for link in parser.links:
            target = urlsplit(link)
            if target.scheme or target.netloc:
                if target.scheme != 'https' or target.netloc not in {'github.com', 'www.rocket.chat', 'learn.microsoft.com'}:
                    raise ValueError('Unexpected external link: ' + link)
                continue
            path = unquote(target.path) or page
            if not (out / path).is_file():
                raise ValueError('Broken site link: ' + link)
            if target.fragment and path in pages and target.fragment not in pages[path].ids:
                raise ValueError('Broken section anchor: ' + link)
    print(f'Built AmiRocket website: {out}')
    print(f'Website revision: {revision}')
    print(f'Checked {count} page links and assets; release downloads use GitHub.')
    return out

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    args = parser.parse_args()
    build()
