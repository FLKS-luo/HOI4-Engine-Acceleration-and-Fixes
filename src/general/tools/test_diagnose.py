"""Regression for the read-only diagnosis report. Fixtures are text, never patched game files."""
import sys
from pathlib import Path
from diagnose import compare, parse

def main(src):
    ref = Path(src).read_text('ascii')
    version, ok, rows = parse(ref)
    assert ok and compare(ref, ref)[0] == 0
    layout = next((line for line in ref.splitlines() if line.startswith('LAYOUT1\t')), None)
    if layout:
        fields = layout.split('\t')
        for i in range(3, 9):
            edited = fields[:]
            edited[i] = f'{int(edited[i], 16)+4:X}'
            status, message = compare(ref, ref.replace(layout, '\t'.join(edited)))
            assert status == 3 and '位置变化' in message
        incomplete = fields[:]
        incomplete[1:4] = ['0', '5', '0']
        assert compare(ref, ref.replace(layout, '\t'.join(incomplete)))[0] == 3
        for bad in ('', layout + '\n' + layout + '\n', '\t'.join(fields[:-1]) + '\n'):
            try:
                compare(ref, ref.replace(layout + '\n', bad))
            except ValueError:
                continue
            raise AssertionError('incorrectly accepted partial layout')
        print('PASS 6 field-only changes, partial resolution and missing, duplicate, incomplete layouts')
    normal = next(line for line in ref.splitlines() if '\tverified\t' in line)
    name = normal.split('\t')[1]
    for problem in ['length', 'unresolved', 'mismatch']:
        bad = ref.replace(normal, normal.replace('verified', problem))
        tail = bad.strip().splitlines()[-1].split('\t')
        orig = '\t'.join(tail)
        tail[2] = '1'
        status, message = compare(ref, bad.replace(orig, '\t'.join(tail)))
        assert status == 3 and name in message.split('【需适配】')[1].split('【待核验】')[0]
    moved = ref.replace(version[0], '00010101', 1)
    assert compare(ref, moved)[0] == 3
    edge = rows['hourly_tick'][1]
    assert compare(ref, ref.replace(f'{edge:08X}', f'{edge+16:08X}', 1))[0] == 3
    for broken in [ref.replace(normal+'\n', ''), ref.replace(normal, normal+'\n'+normal),
                   ref.split('END\t')[0], ref.replace(normal, normal.replace('verified', 'other'))]:
        try:
            compare(ref, broken)
        except ValueError:
            continue
        raise AssertionError('accepted invalid report')
    print('PASS known baseline; changed version, moved boundary, 3 failed contracts and 4 incomplete formats rejected')

if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('enable assertions')
    main(sys.argv[1])
