"""Latch's Outputs column (the owner, 2026-12-05): a row's loader turns while its file downloads; the row's Play auditions
its file and shows Stop while it sounds (a press then stops it, and once the file has played out the next press plays it
again); a finished row's file is renamed in place (F2, a double-click on its name, the row's right-click menu), never
over a file already there and never to a name the system refuses, each refusal said in a dialog. Headless, on a scratch
data root and output folder (Save to's picker answers WDN_SAVE_DIR headless), with the stand-in yt-dlp
(tests/extract_names/fake_ytdlp.cpp: a near-silent WAV whose download takes ms= long):

    cmake -S tests/extract_names -B <dir> && cmake --build <dir> --config Release
    python native/tests/outputs/check_outputs.py <latch-gui.exe> --fake <dir>/Release/yt-dlp.exe [--latch <core>] [--keep DIR]

The audition opens the default output device (the file is near silence). Each run starts with a short pass that reads
the row's id (the ids are the same for the same steps). Exit 0 when all hold.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
SIZE = '1238,785'
failed = 0


def check(ok, what):
    global failed
    print(('  ok   ' if ok else '  FAIL ') + what)
    failed += not ok


def tick(n):   # (a headless wait does not tick: what a tick drives moves in ticks + short waits)
    return [{'ticks': 1}, {'wait': 16}] * n


def prelude(url):
    return [{'wait': 1500}, {'ticks': 30}, {'click': 'dialog/item:I Agree'}, {'ticks': 5}, {'click': 'latch-app/item:pickdir'},
            {'ticks': 5}, {'click': 'ext-field:prompt'}, {'keys': url + '{enter}'}] + tick(60) + [{'click': 'latch-app/item:extract'}]


def run(a, work, steps):
    o = work.replace('\\', '/')

    def sub(s):   # ($O: this run's folder)
        for k in ('tree', 'screenshot'):
            if k in s:
                return dict(s, **{k: s[k].replace('$O', o)})
        return s

    steps = [sub(s) for s in steps]
    path = os.path.join(work, 'steps.json')
    json.dump(steps, open(path, 'w', encoding='utf-8'), indent=1)
    env = dict(os.environ, LATCH_EXE=a.latch, LATCH_YTDLP=a.fake, WDN_SAVE_DIR=os.path.join(work, 'out'))
    env.pop('WDN_WRITES', None)
    r = subprocess.run([a.exe, '--data-dir', os.path.join(work, 'data'), '--size', SIZE, '--steps', path],
                       capture_output=True, text=True, errors='replace', env=env, timeout=600)
    open(os.path.join(work, 'run.log'), 'w', encoding='utf-8').write(r.stdout + '\n---- stderr ----\n' + r.stderr)
    return r


def fresh(base, name, files=()):
    work = os.path.join(base, name)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'data'))
    os.makedirs(os.path.join(work, 'out'))
    for f, data in files:
        open(os.path.join(work, 'out', f), 'wb').write(data)
    return work


def tree(work, name):
    p = os.path.join(work, name + '.json')
    return json.load(open(p, encoding='utf-8')) if os.path.isfile(p) else {}


def window(t):
    for n in t.get('body', {}).get('children', []):
        if n.get('name') == 'latch-app':
            return n
    return {}


def overlay(t, name):
    return next((o for o in t.get('overlays', []) if o.get('name') == name and o.get('visible', True)), None)


def item(node, label):
    return next((i for i in node.get('items', []) if i['label'] == label), None)


def row_id(a, base, url):   # (the first pass: the outputs row's id)
    work = fresh(base, 'ids')
    run(a, work, prelude(url) + tick(30) + [{'tree': '$O/ids.json'}])
    for i in window(tree(work, 'ids')).get('items', []):
        if i['label'].startswith('item:'):
            return int(i['label'][5:])
    return 0


def live(a, base):
    url = 'https://example.test/watch?t=ToneLive&id=100&ms=4000'   # (100000 frames: 2.3 s of near silence)
    rid = row_id(a, base, url)
    check(rid > 0, 'live: the download lands a row in Outputs (id %d)' % rid)
    if not rid:
        return
    work = fresh(base, 'live')
    play = {'click': 'latch-app/item:play:%d' % rid}
    steps = prelude(url) + tick(50) + [{'tree': '$O/dl.json'}]
    for k in range(4):
        steps += [{'screenshot': '$O/spin%d.png' % k}] + tick(8)
    steps += tick(320) + [{'tree': '$O/done.json'}, {'hover': 'latch-app/item:item:%d' % rid}] + tick(20)
    steps += [play] + tick(15) + [{'tree': '$O/play1.json'}, {'screenshot': '$O/play1.png'}]
    steps += [play] + tick(15) + [{'tree': '$O/stop1.json'}]
    steps += [play] + tick(15) + [{'tree': '$O/play2.json'}] + tick(220) + [{'tree': '$O/ended.json'}]
    steps += [play] + tick(15) + [{'tree': '$O/play3.json'}]
    r = run(a, work, steps)
    check(r.returncode == 0, 'live: the run (exit %d)' % r.returncode)
    dl = window(tree(work, 'dl'))
    check(('download:extracting:ToneLive' in str(dl.get('items'))) or ('download:queued:ToneLive' in str(dl.get('items'))),
          'live: the row is downloading when the loader is looked at')
    box = item(dl, 'item:%d' % rid)
    if box:
        crop = (box['x'] + 6, box['y'] + 4, box['x'] + 18, box['y'] + 16)   # (the row's status glyph, 10 px at x + 11)
        shots = [os.path.join(work, 'spin%d.png' % k) for k in range(4)]
        frames = {Image.open(s).convert('RGB').crop(crop).tobytes() for s in shots if os.path.isfile(s)}
        check(len(frames) >= 2, 'live: the loader turns while the file downloads (%d different frames of 4)' % len(frames))
    else:
        check(False, 'live: the row is there to look at its loader')
    done = window(tree(work, 'done'))
    check('download:done:ToneLive' in str(done.get('items')) and os.path.isfile(os.path.join(work, 'out', 'ToneLive.wav')),
          'live: the download finished into the scratch folder')
    v = {k: window(tree(work, k)).get('value', '') for k in ('play1', 'stop1', 'play2', 'ended', 'play3')}
    s = ', sounding %d' % rid
    check(s in v['play1'], 'live: Play auditions the row\'s file')
    check(s not in v['stop1'], 'live: a second press (Stop) stops it')
    check(s in v['play2'], 'live: a third press plays it again')
    check(s not in v['ended'], 'live: the row shows Play again once the file has played out')
    check(s in v['play3'], 'live: after it played out, the next press plays it again')
    shot = os.path.join(work, 'play1.png')
    p1 = item(window(tree(work, 'play1')), 'play:%d' % rid)
    if p1 and os.path.isfile(shot):   # (Stop drawn: the play triangle's slot holds a square now)
        im = Image.open(shot).convert('RGB').crop((p1['x'], p1['y'], p1['x'] + p1['w'], p1['y'] + p1['h']))
        lit = [px for px in im.getdata() if sum(px) > 300]
        xs, ys = [i % im.width for i, px in enumerate(im.getdata()) if sum(px) > 300], [i // im.width for i, px in enumerate(im.getdata()) if sum(px) > 300]
        square = bool(lit) and (max(xs) - min(xs)) == (max(ys) - min(ys))
        check(square, 'live: the sounding row\'s button is drawn as Stop (a square)')


def rename(a, base):
    url = 'https://example.test/watch?t=ToneName&id=40&ms=200'
    rid = row_id(a, base, url)
    check(rid > 0, 'rename: the download lands a row in Outputs (id %d)' % rid)
    if not rid:
        return
    work = fresh(base, 'rename', [('Taken.wav', b'already here')])
    row = 'latch-app/item:item:%d' % rid
    steps = prelude(url) + tick(120) + [{'tree': '$O/r0.json'}, {'click': row}, {'ticks': 3}]
    # F2, a new name, Enter
    steps += [{'keys': '{f2}'}, {'ticks': 3}, {'tree': '$O/r1.json'}, {'keys': 'Renamed{enter}'}] + tick(20) + [{'tree': '$O/r2.json'}]
    # a name already there: the dialog, the file there untouched; OK opens the field again on the typed name, Escape leaves it
    steps += [{'keys': '{f2}'}, {'ticks': 3}, {'keys': 'Taken{enter}'}] + tick(20) + [{'tree': '$O/r3.json'}]
    steps += [{'click': 'dialog/item:OK'}] + tick(5) + [{'tree': '$O/r4.json'}, {'keys': '{esc}'}, {'ticks': 3}, {'tree': '$O/r5.json'}]
    # a name the system refuses
    steps += [{'keys': '{f2}'}, {'ticks': 3}, {'keys': 'a?b{enter}'}] + tick(10) + [{'tree': '$O/r6.json'}]
    steps += [{'click': 'dialog/item:OK'}] + tick(5) + [{'keys': '{esc}'}, {'ticks': 3}, {'tree': '$O/r7.json'}]
    # a double-click on the name opens the field; Escape keeps the name
    steps += [{'dclick': row}, {'ticks': 3}, {'tree': '$O/r8.json'}, {'keys': 'Ignored{esc}'}, {'ticks': 3}, {'tree': '$O/r9.json'}]
    # the row's right-click menu: Rename
    steps += [{'rclick': row}, {'ticks': 5}, {'tree': '$O/r10.json'}]
    r = run(a, work, steps)
    check(r.returncode == 0, 'rename: the first run (exit %d)' % r.returncode)
    out = os.path.join(work, 'out')
    w = {k: window(tree(work, k)) for k in ('r0', 'r1', 'r2', 'r4', 'r5', 'r7', 'r8', 'r9')}
    t = {k: tree(work, k) for k in ('r3', 'r6', 'r10')}
    ren = ', renaming %d' % rid
    check('download:done:ToneName' in str(w['r0'].get('items')), 'rename: the row is finished')
    check(ren in w['r1'].get('value', ''), 'rename: F2 opens the field on the picked row')
    check('download:done:Renamed -> ' in str(w['r2'].get('items')) and ren not in w['r2'].get('value', ''),
          'rename: Enter renames it; the row shows the new name')
    d = overlay(t['r3'], 'dialog')
    check(d is not None and 'Name already in use' in json.dumps(d), 'rename: a name already in the folder is refused in a dialog')
    check(ren in w['r4'].get('value', ''), 'rename: OK opens the field again')
    check(ren not in w['r5'].get('value', '') and 'download:done:Renamed -> ' in str(w['r5'].get('items')), 'rename: Escape keeps the name')
    d = overlay(t['r6'], 'dialog')
    check(d is not None and 'Not a valid file name' in json.dumps(d), 'rename: a name with ? is refused in a dialog')
    check('download:done:Renamed -> ' in str(w['r7'].get('items')), 'rename: the refused name changed nothing')
    check(ren in w['r8'].get('value', ''), 'rename: a double-click on the name opens the field')
    check(ren not in w['r9'].get('value', '') and 'download:done:Renamed -> ' in str(w['r9'].get('items')), 'rename: Escape after typing keeps the name')
    menu = [o for o in t['r10'].get('overlays', []) if any(i['label'].startswith('Rename') for i in o.get('items', []))]
    check(bool(menu), 'rename: the row\'s right-click menu has Rename')
    names = sorted(os.listdir(out))
    check(names == ['Renamed.wav', 'Taken.wav'], 'rename: on disk: %s' % names)
    check(open(os.path.join(out, 'Taken.wav'), 'rb').read() == b'already here', 'rename: the file already there is untouched')

    # the menu's Rename, a case-only change, a rename while the file sounds
    if not menu:
        return
    rn = next(i for i in menu[0]['items'] if i['label'].startswith('Rename'))
    work2 = fresh(base, 'rename2', [('Taken.wav', b'already here')])
    steps = prelude(url) + tick(120) + [{'click': row}, {'ticks': 3}, {'rclick': row}, {'ticks': 5},
                                        {'click': [rn['x'] + rn['w'] // 2, rn['y'] + rn['h'] // 2]}, {'ticks': 3}, {'tree': '$O/m1.json'},
                                        {'keys': 'Final{enter}'}] + tick(20) + [{'tree': '$O/m2.json'}]
    steps += [{'keys': '{f2}'}, {'ticks': 3}, {'keys': 'final{enter}'}] + tick(20) + [{'tree': '$O/m3.json'}]
    steps += [{'hover': row}] + tick(20) + [{'click': 'latch-app/item:play:%d' % rid}] + tick(10) + [{'tree': '$O/m4.json'}]
    steps += [{'click': row}, {'ticks': 3}, {'keys': '{f2}'}, {'ticks': 3}, {'keys': 'Playing{enter}'}] + tick(60) + [{'tree': '$O/m5.json'}]
    r = run(a, work2, steps)
    check(r.returncode == 0, 'rename: the second run (exit %d)' % r.returncode)
    m = {k: window(tree(work2, k)) for k in ('m1', 'm2', 'm3', 'm4', 'm5')}
    check(ren in m['m1'].get('value', ''), 'rename: the menu\'s Rename opens the field')
    check('download:done:Final -> ' in str(m['m2'].get('items')), 'rename: renamed from the menu')
    check('download:done:final -> ' in str(m['m3'].get('items')), 'rename: a change of case alone renames it')
    check(', sounding %d' % rid in m['m4'].get('value', ''), 'rename: the file sounds before the next rename')
    check('download:done:Playing -> ' in str(m['m5'].get('items')) and ', sounding' not in m['m5'].get('value', ''),
          'rename: a sounding file is let go (its audition stops) and renamed')
    names = sorted(os.listdir(os.path.join(work2, 'out')))
    check(names == ['Playing.wav', 'Taken.wav'], 'rename: on disk: %s' % names)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('--fake', required=True)
    ap.add_argument('--latch', default=os.path.join(ROOT, 'build', 'Release', 'latch.exe'))
    ap.add_argument('--keep')
    a = ap.parse_args()
    a.exe, a.fake, a.latch = (os.path.abspath(p) for p in (a.exe, a.fake, a.latch))
    base = a.keep or tempfile.mkdtemp(prefix='latch-outputs-')
    os.makedirs(base, exist_ok=True)
    print('live (the loader, Play / Stop):')
    live(a, base)
    print('rename:')
    rename(a, base)
    print(('%d failed' % failed) if failed else 'all passed', '(work in %s)' % base)
    if not a.keep and not failed:
        shutil.rmtree(base, ignore_errors=True)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
