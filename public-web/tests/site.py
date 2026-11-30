#!/usr/bin/env python3
"""Prepared-site content identity, mixed-deployment detection and checksum checks."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
WEB = ROOT / 'public-web'
count = 0

def check(value):
    global count
    count += 1
    if not value:
        raise AssertionError(f'Site check {count} failed')

def build():
    subprocess.run(['python3', str(WEB / 'prepare.py')], check=True, capture_output=True)
    return json.loads((WEB / 'dist/site.json').read_text())

def info(site):
    result = subprocess.run(['php', '-r', '$_GET["format"]="json";include $argv[1];', str(site / 'site-info.php')], check=True, capture_output=True, text=True)
    return json.loads(result.stdout)

first = build()
check(len(first['revision']) == 64)
rendered = subprocess.run(['php', str(WEB / 'dist/index.php')], check=True, capture_output=True, text=True).stdout
check('assets/screenshots/notifications.png?v=' in rendered)
check('data-screenshot-src="assets/screenshots/chat-nord.png?v=' in rendered)
check(first['revision'] == build()['revision'])
with tempfile.TemporaryDirectory(prefix='amirocket-site-test-') as directory:
    site = Path(directory) / 'site'
    shutil.copytree(WEB / 'dist', site)
    check(info(site)['integrity']['status'] == 'complete')
    css = site / 'styles.css'
    original = css.read_bytes()
    css.write_bytes(original + b'\n/* mixed deployment */\n')
    check(info(site)['integrity'] == {'status': 'mismatch', 'changed': ['styles.css']})
    css.write_bytes(original)
    check(info(site)['integrity']['status'] == 'complete')
    css.unlink()
    check('styles.css' in info(site)['integrity']['changed'])
    css.write_bytes(original)
    manifest = json.loads((site / 'site.json').read_text())
    manifest['revision'] = '0' * 64
    (site / 'site.json').write_text(json.dumps(manifest))
    check('Manifest revision' in info(site)['integrity']['changed'])
    (site / 'site.json').unlink()
    check(info(site)['integrity']['status'] == 'unprepared')
    archive = Path(directory) / 'AmiRocket.lha'
    archive.write_bytes(b'checksum guide fixture\n')
    checksum = archive.with_suffix('.lha.sha256')
    checksum.write_text(hashlib.sha256(archive.read_bytes()).hexdigest() + '  AmiRocket.lha\n')
    shasum = shutil.which('shasum')
    if shasum:
        command = [shasum, '-a', '256', '-c', checksum.name]
        check(subprocess.run(command, cwd=directory, capture_output=True).returncode == 0)
        archive.write_bytes(b'changed')
        check(subprocess.run(command, cwd=directory, capture_output=True).returncode != 0)
print(f'{count} prepared-site and verification checks passed.')
