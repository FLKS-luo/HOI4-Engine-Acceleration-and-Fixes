"""Compare two offline HEAF scans. Never load the game, change an override or install a module."""
from collections import Counter
from datetime import datetime
from pathlib import Path
import argparse
import subprocess
import sys

BOUNDARIES = {'hourly_tick', 'task_wait', 'task_init', 'worker_entry', 'swapchain_present'}
REASON = {'unresolved': '无法定位', 'length': '入口长度或范围不符', 'mismatch': '结构偏移契约不符'}


def require(ok):
    if not ok:
        raise ValueError('扫描结果不完整或格式不匹配')


FIELDS = ('任务等待 · 任务指针', '任务等待 · 状态', '工作线程 · 优先级',
          '画面提交 · 垂直同步', '游戏状态 · 国家索引', '游戏状态 · 国家列表')


MP_REASONS = {
    'ok': '通过', 'image': '游戏映像变更', 'world-slot': '世界指针位置变更',
    'hour-entry': '小时入口变更', 'world-load': '世界读取变更', 'hour-call': '小时调用变更',
    'multi-test': '多人条件变更', 'count-read': '人数读取变更',
    'list-read': '名单位置变更', 'speed-read': '速度读取变更',
}


def decode_all(text):
    """LAYOUT1 is optional for existing baselines only. Compare like with like."""
    header, *lines, tail = text.strip().splitlines()
    tag, stamp, size, core = header.split('\t')
    require(tag == 'IMAGE' and int(stamp, 16) > 0 and int(size, 16) > 0 and core in ('0', '1'))
    layout = None
    if lines and lines[0].startswith('LAYOUT1\t'):
        tag, ok, resolved, *fields = lines.pop(0).split('\t')
        offsets = tuple(int(v, 16) for v in fields)
        require(len(fields) == len(FIELDS) and all(0 <= v <= 0xffffffff for v in offsets))
        require(ok in ('0', '1') and 0 <= int(resolved) <= len(FIELDS))
        require(ok == '0' or (int(resolved) == len(FIELDS) and all(offsets)))
        layout = (ok == '1', int(resolved), offsets)
    mp = None
    if lines and lines[0].startswith('MPGUARD2\t'):
        require(layout is not None)
        _, why, world, tick, offset = lines.pop(0).split('\t')
        require(why in MP_REASONS)
        pos = tuple(int(v, 16) for v in (world, tick, offset))
        require(all(0 <= v <= 0xffffffff for v in pos))
        if why == 'ok':
            require(all(pos) and max(pos) < int(size, 16))
        mp = why, pos
    rows = {}
    for line in lines:
        tag, name, state, rva, length = line.split('\t')
        require(tag == 'ENTRY' and name and name not in rows and state in {*REASON, 'verified', 'located'})
        addr, span = int(rva, 16), int(length)
        if state not in REASON:
            require(0 < addr < int(size, 16) and 5 <= span <= 255 and addr + span <= int(size, 16))
        rows[name] = state, addr, span
    tag, slots, failed, unknown = tail.split('\t')
    counts = Counter(x[0] for x in rows.values())
    require(tag == 'END' and BOUNDARIES <= rows.keys() and int(slots) + len(BOUNDARIES) == len(rows))
    require(sum(counts[k] for k in REASON) == int(failed) and counts['located'] == int(unknown))
    if mp and mp[0] == 'ok':
        require(mp[1][1] == rows['hourly_tick'][1])
    return (stamp, size), core == '1', rows, layout, mp


def decode(text):
    return decode_all(text)[:4]


def parse(text):
    return decode(text)[:3]


def compare_layout(prior, current):
    require((prior is None) == (current is None))
    if prior is None:
        return True, ['旧格式基线：未检查调度和游戏状态字段。']
    require(prior[0])
    ok, resolved, offsets = current
    differences = [f'  {field}：+0x{a:X} → +0x{b:X}' for field, a, b
                   in zip(FIELDS, prior[2], offsets) if a != b]
    result = '与基线一致' if ok and not differences else ('位置变化，需复核' if ok else '解析不完整，需适配')
    return ok and not differences, [f'调度与游戏状态字段：{resolved}/{len(FIELDS)}，{result}', *differences]


def compare(baseline, actual, supplemental=()):
    ref, ready, old, prior, old_mp = decode_all(baseline)
    require(ready and all(r[0] not in REASON for r in old.values()))
    version, core, rows, layout, mp = decode_all(actual)
    require(bool(old_mp) == bool(mp))
    if old_mp:
        require(old_mp[0] == 'ok')
        reason, (world, tick, offset) = mp
        detail = f'联机识别：{MP_REASONS[reason]} · 世界 {world:08X} / 小时 {tick:08X} / 人数 +{offset:X}'
        if mp != old_mp:
            if reason == 'ok':
                detail = '联机识别：位置与基线不符。' + detail.split(' · ', 1)[1]
            detail += '。保留原生传档、存档与画面保护。先复核 mp_guard.h 和解析入口；不得复用旧地址。'
        supplemental = [(mp == old_mp, detail), *supplemental]
    aligned, field_report = compare_layout(prior, layout)
    good, repair, review, details = [], [], [], []
    moved_names = set()
    for name in sorted(rows.keys() | old.keys()):
        state, addr, span = rows.get(name, ('absent', 0, 0))
        prev = old.get(name)
        moved = prev is not None and prev[1:] != (addr, span)
        if state in REASON:
            dest, note = repair, REASON[state]
        elif prev is None or state == 'absent':
            dest, note = review, '清单增减，请核对工具与基线'
        elif state == 'located':
            dest, note = review, '仅定位，无结构契约'
        else:
            dest, note = good, '结构契约通过'
        if moved:
            moved_names.add(name)
            note += f'；原位置 {prev[1]:08X}/{prev[2]}'
        dest.append(name)
        details.append((dest, moved, f'{name:<36} {addr:08X} / {span:2d}    {note}'))
    changed = version != ref
    clean = (not changed and aligned and core and not repair and set(review) == BOUNDARIES and
             rows == old and all(ok for ok, msg in supplemental))
    result = '与已测基线一致' if clean else '需复核，保留原版本限制'
    out = [f'HEAF 本机兼容诊断  |  {result}',
           f'游戏标识：{version[0]} / {version[1]}    对照：{ref[0]} / {ref[1]}',
           f'核心定位：{"通过" if core else "不完整"}    结构通过 {len(good)}    需适配 {len(repair)}    待核验 {len(review)}']
    out.extend(field_report)
    if supplemental:
        out.extend(msg for ok, msg in supplemental)
    if moved_names:
        out.append(f'入口位置或长度变化 {len(moved_names)} 项（各组内置顶），请复核受影响模块。')
    if changed:
        out.append('版本标识变化。先复核安装器版本条件和调度入口，不自动放行。')
    if not core:
        out.append('优先检查内存分配、任务等待和小时模拟入口。')
    out += ['常规入口统计不含私测项。静态检查不验证存档、硬件拓扑和实机效果。', '列：名称、相对位置 / 入口字节数、结论。']
    for group, label in [(repair, '需适配'), (review, '待核验'), (good, '结构通过')]:
        if group:
            out += ['', f'【{label}】'] + [line for first in (True, False)
                                             for which, moved, line in details
                                             if group is which and moved == first]
    return (0 if clean else 3), '\n'.join(out) + '\n'


def main(supplement=None):
    here = Path(__file__).resolve().parent
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('game', type=Path)
    ap.add_argument('--require-layout', action='store_true', help='reject legacy baseline without structure offsets')
    ap.add_argument('--require-mp', action='store_true', help='require a --diagnose-player baseline')
    ap.add_argument('--scanner', type=Path, default=here / 'test_hoi4_offline.exe')
    ap.add_argument('--baseline', type=Path, default=here / 'baseline.tsv')
    ap.add_argument('--reports', type=Path, default=here / 'reports')
    args = ap.parse_args()
    try:
        src = args.game.resolve(strict=True)
        baseline = args.baseline.read_text('ascii')
        before = src.stat()
        layout, mp = decode_all(baseline)[3:]
        if args.require_mp and not mp:
            raise ValueError('缺少联机判据：使用已验收版本的 --diagnose-player 基线')
        require(layout is not None or not args.require_layout)
        mode = '--diagnose-player' if mp else ('--diagnose-layout' if layout is not None else '--diagnose')
        proc = subprocess.run([args.scanner.resolve(strict=True), mode, src],
                              capture_output=True, timeout=120)
        if proc.returncode not in (0, 3):
            raise ValueError('无法完成离线扫描，请核对游戏文件、工具版本和外部覆盖配置')
        text = proc.stdout.decode('ascii')
        extra = supplement(src, parse(text)[0]) if supplement else ()
        require(not supplement or bool(extra))
        after = src.stat()
        require((before.st_size, before.st_mtime_ns) == (after.st_size, after.st_mtime_ns))
        status, report = compare(baseline, text, extra)
        require(proc.returncode == 0 or status != 0)
        folder = args.reports / datetime.now().strftime('%Y%m%d-%H%M%S-%f')
        folder.mkdir(parents=True, exist_ok=False)
        (folder / 'scan.tsv').write_text(text, encoding='ascii')
        path = folder / '诊断结果.txt'
        path.write_text(report, encoding='utf-8-sig')
        print('\n'.join(report.splitlines()[:4 + len(extra) + int(bool(mp))]), path, sep='\n')
        return status
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        print(f'未得出兼容结论：{exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
