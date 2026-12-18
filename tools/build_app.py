"""Baut DINO.APP fuer den Siemens IC35 mit SDCC.
Aufbau von APP-Header, Einsprung (0x4000) und Firmware-Bruecke uebernommen aus
ThunderSooS/ic35-viergewinnt (dort am Geraet getestet, Adressen dort ermittelt)."""
import hashlib
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build' / 'work'
OUT = ROOT / 'build' / 'IC35-DINO'
SAVE = ['push af', 'push bc', 'push de', 'push hl', 'push ix', 'push iy']
RESTORE = ['pop iy', 'pop ix', 'pop hl', 'pop de', 'pop bc', 'pop af', 'ret']


def package(code):
    if not code or len(code) > 16384:
        raise ValueError('Invalid code length')
    header = (bytes.fromhex('80f60040040000400000ffff1e00')
              + b'IC35 TEST 001'.ljust(30, b'\0')
              + bytes.fromhex('1600') + bytes(22))
    return header + code + b'\xff' * (81920 - len(code))


def bridge_source():
    lines = ['.module game_bridge', '.area _CODE']
    for name, address, indices in [('fw_clear', '0x3799', None),
                                   ('fw_text', '0x3b0d', [2, 1, 0]),
                                   ('fw_char', '0x389f', [2, 1, 0])]:
        lines += ['_' + name + '::'] + SAVE
        if indices is None:
            for value in [160, 239, 0, 0, 0]:
                lines += ['ld hl,#' + str(value), 'push hl']
            words = 5
        else:
            lines += ['ld ix,#0', 'add ix,sp']
            for index in indices:
                offset = 14 + 2 * index
                lines += ['ld l,' + str(offset) + '(ix)', 'ld h,' + str(offset + 1) + '(ix)', 'push hl']
            lines += ['ld hl,#1', 'push hl']
            words = 4
        lines += ['call ' + address] + ['pop af'] * words + RESTORE
    lines += ['_fw_fill::'] + SAVE + ['ld ix,#0', 'add ix,sp']
    for index in [4, 3, 2, 1, 0]:
        offset = 14 + 2 * index
        lines += ['ld l,' + str(offset) + '(ix)', 'ld h,' + str(offset + 1) + '(ix)', 'push hl']
    lines += ['call 0x3799'] + ['pop af'] * 5 + RESTORE
    for name, address in [('fw_key', '0x3bec'), ('fw_poll', '0x3c6d')]:
        lines += ['_' + name + '::', 'push af', 'push bc', 'push de', 'push ix', 'push iy',
                  'call ' + address, 'pop iy', 'pop ix', 'pop de', 'pop bc', 'pop af', 'ret']
    return '\n'.join(lines) + '\n'


ENTRY = """.module game_entry
.globl _game_main
.area _ENTRY (ABS)
.org 0x4000
_entry::
 push af
 push bc
 push de
 push hl
 push ix
 push iy
 call _game_main
 pop iy
 pop ix
 pop hl
 pop de
 pop bc
 pop af
 ret
.area _CODE
"""


def read_image(text):
    image = bytearray([255] * 16384)
    used = set()
    ended = False
    for line in text.splitlines():
        if not line.strip():
            continue
        if ended or not line.startswith(':'):
            raise ValueError('Invalid HEX framing')
        record = bytes.fromhex(line[1:])
        if len(record) < 5 or len(record) != record[0] + 5 or sum(record) & 255:
            raise ValueError('Invalid HEX record')
        address = int.from_bytes(record[1:3], 'big')
        kind = record[3]
        if kind == 1:
            ended = True
        elif kind == 0:
            for i, value in enumerate(record[4:-1]):
                target = address + i
                if not 0x4000 <= target < 0x8000 or target in used:
                    raise ValueError('Code overlap or out of first ROM bank')
                image[target - 0x4000] = value
                used.add(target)
        else:
            raise ValueError('Unsupported HEX record type')
    if not ended or 0x4000 not in used:
        raise ValueError('Missing entry or EOF')
    return bytes(image), len(used)


def run(*args):
    subprocess.run([str(a) for a in args], cwd=ROOT, check=True)


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(parents=True, exist_ok=True)
    (WORK / 'entry.s').write_text(ENTRY)
    (WORK / 'bridge.s').write_text(bridge_source())
    for name in ['entry', 'bridge']:
        run('sdasz80', '-plosgff', '-o', WORK / (name + '.rel'), WORK / (name + '.s'))
    run('sdcc', '-mz80', '--sdcccall', '1', '--std-c89', '--opt-code-size',
        '-c', ROOT / 'src/game.c', '-o', WORK / 'game.rel')
    game_asm = (WORK / 'game.asm').read_text()
    for helper in ['__mulint', '__divuint', '__moduint', '__divsint', '__modsint']:
        if re.search(r'\bcall\s+' + helper + r'\b', game_asm):
            raise ValueError('Unexpected runtime helper: ' + helper)
    run('sdcc', '-mz80', '--sdcccall', '1', '--no-std-crt0',
        '--code-loc', '0x4200', '--data-loc', '0x8000', '-Wl-m',
        WORK / 'entry.rel', WORK / 'bridge.rel', WORK / 'game.rel', '-o', WORK / 'game.ihx')
    mapping = (WORK / 'game.map').read_text()
    for section in ['DATA', 'INITIALIZED', 'BSS']:
        for value in re.findall(r'\b([0-9A-Fa-f]{8})\s+l__' + section + r'\b', mapping):
            if int(value, 16):
                raise ValueError('Unexpected global RAM allocation: ' + section)
    bank, used = read_image((WORK / 'game.ihx').read_text())
    if not bank.startswith(bytes.fromhex('f5c5d5e5dde5fde5')):
        raise ValueError('Missing entry register preservation')
    app = bytearray(package(bank))
    app[14:44] = b'Dino'.ljust(30, b'\0')
    (OUT / 'DINO.APP').write_bytes(app)
    (OUT / 'BUILD-INFO.json').write_text(json.dumps({
        'version': 'DINO 001', 'status': 'NOT_DEVICE_VERIFIED',
        'bytes': len(app), 'linked_bytes': used,
        'sha256': hashlib.sha256(app).hexdigest(),
        'source_sha256': hashlib.sha256((ROOT / 'src/game.c').read_bytes()).hexdigest(),
    }, indent=2) + '\n')
    (OUT / 'START.txt').write_text(
        'DINO 001 - EXPERIMENTELL, NICHT AM GERAET GETESTET\n'
        'Organizer-Daten und Karte sichern. TEST001.APP und VIER.APP nicht ueberschreiben.\n'
        'DINO.APP nach IC35/APP/DINO.APP kopieren.\n'
        'Start: Enter/Leer/Hoch. Sprung: Hoch/Leer/Enter. Ducken: Runter. Q: Ende.\n'
        'Tempo: FRAME_DELAY in src/game.c anpassen. Bei Haenger Geraet zuruecksetzen.\n',
        encoding='ascii')
    for name in ['game.map', 'game.ihx', 'game.asm']:
        (OUT / name).write_bytes((WORK / name).read_bytes())
    print(json.dumps({'app': 'DINO.APP', 'bytes': len(app)}))


if __name__ == '__main__':
    main()
