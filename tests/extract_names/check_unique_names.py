"""Two links whose titles match land as two files (the owner, 2026-12-05: the second link's download "saw the output
already there" and came back as the first link's file). Runs `latch extract` with a stand-in yt-dlp
(fake_ytdlp.cpp: the title is the link's t=, the file's size its id=) on a scratch data root and output folder.

    cmake -S tests/extract_names -B <dir> && cmake --build <dir> --config Release
    python tests/extract_names/check_unique_names.py --fake <dir>/Release/yt-dlp.exe [--latch build/Release/latch.exe]

Per mode (audio, video): two links at once, then a third after them, all titled "Same Title". Each must report its
own file (different sizes), three files in the folder, no staging folder left. Exit 0 when all hold.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))


def start(latch, fake, data, out, ident, video):
    args = [latch, 'extract', 'https://example.test/watch?t=Same Title&id=%d' % ident, out]
    if video:
        args.append('--video')
    env = dict(os.environ, LATCH_YTDLP=fake, LATCH_DATA_ROOT=data)
    return subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env)


def done_path(p):
    out, _ = p.communicate(timeout=120)
    for line in out.decode('utf-8', 'replace').splitlines():
        try:
            ev = json.loads(line)
        except ValueError:
            continue
        if ev.get('type') == 'done':
            return ev.get('output', '')
        if ev.get('type') == 'error':
            return 'ERROR ' + ev.get('message', '')
    return 'no done event'


def mode(latch, fake, base, video):
    data, out = os.path.join(base, 'data'), os.path.join(base, 'out')
    os.makedirs(data)
    os.makedirs(out)
    a, b = start(latch, fake, data, out, 1, video), start(latch, fake, data, out, 2, video)
    paths = [done_path(a), done_path(b)]
    paths.append(done_path(start(latch, fake, data, out, 3, video)))
    fails = []
    sizes = []
    for k, p in enumerate(paths, 1):
        if not os.path.isfile(p):
            fails.append('link %d: %s' % (k, p))
            continue
        sizes.append(os.path.getsize(p))
    if len(set(paths)) != 3:
        fails.append('reported paths: %s' % [os.path.basename(p) for p in paths])
    if len(set(sizes)) != len(sizes):
        fails.append('two links share one file (sizes %s)' % sizes)
    names = sorted(os.listdir(out))
    media = [n for n in names if not n.startswith('.')]
    if len(media) != 3 or len(names) != 3:
        fails.append('folder holds %s' % names)
    return fails


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fake', required=True)
    ap.add_argument('--latch', default=os.path.join(ROOT, 'build', 'Release', 'latch.exe'))
    ap.add_argument('--keep')
    a = ap.parse_args()
    base = a.keep or tempfile.mkdtemp(prefix='latch-names-')
    failed = 0
    for name, video in (('audio', False), ('video', True)):
        work = os.path.join(base, name)
        shutil.rmtree(work, ignore_errors=True)
        fails = mode(os.path.abspath(a.latch), os.path.abspath(a.fake), work, video)
        failed += bool(fails)
        print('%-6s %s' % (name, 'ok' if not fails else 'FAILED: ' + '; '.join(fails)), flush=True)
    if not a.keep:
        shutil.rmtree(base, ignore_errors=True)
    print('%d of 2 failed' % failed if failed else 'all ok')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
