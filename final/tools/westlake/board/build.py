#!/usr/bin/env python3
"""Compile the local West Lake photo board from paired renderer captures."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import shutil
import tempfile
from urllib.parse import urlparse

from PIL import Image, ImageOps

from notes import parse_notes, parse_plates

HERE = Path(__file__).resolve().parent
ATLAS = HERE.parents[2] / 'westlake' / 'geo' / 'atlas'
SEASON = ('spring', 'summer', 'autumn', 'winter')
ALIGN = ('bookmark seed spring summer autumn winter weather hour sim_s width height msaa '
         'quality eye_x eye_y eye_z longitude latitude dir_x dir_y dir_z fov_y near far '
         'hour_from light_elapsed_s light_noon light_sunset light_night light_dawn').split()
HOSTS = {'ywhz.hangzhou.com.cn', 'z.hangzhou.com.cn', 'www.theworldofchinese.com',
         'cdn.theworldofchinese.com'}


def check(valid, error):
    if not valid:
        raise ValueError(error)


def read_csv(path):
    with path.open('r', encoding='utf-8-sig', newline='') as stream:
        return list(csv.DictReader(stream))


def write_csv(path, rows):
    with path.open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def unique(rows, field, keys):
    wanted = set(keys)
    result = {}
    for row in rows:
        value = row[field]
        if value in wanted:
            check(value not in result, f'重复记录 {field}={value}')
            result[value] = row
    check(set(result) == wanted, '缺少记录 ' + ', '.join(sorted(wanted - set(result))))
    return result


def validate_link(link, hosts):
    parsed = urlparse(link)
    check(parsed.scheme == 'https' and parsed.netloc in hosts and parsed.path,
          f'请核对来源地址 {link!r}')


def photos(atlas, preview_dir, out):
    notes = parse_notes()
    check(len(notes) == 60 and sum(k.startswith('_K1A') for k in notes) == 30,
          '照片清单应为 30 张出版物照片及 30 张实拍')
    source = unique(read_csv(atlas / 'PhotoReference.csv'), 'id', notes)
    if preview_dir:
        (out / 'personal').mkdir()
    result = {}
    for key, entry in notes.items():
        meta = source[key]
        own = bool(re.fullmatch('_K1A[0-9]{4}', key))
        record = {k: meta[k] for k in ('id', 'subject', 'credit', 'publication', 'capture',
                                       'terms', 'source', 'image_link')}
        record.update(entry)
        record.update(lens='', preview='')
        if own:
            check(Path(meta['source']).stem == key, f'照片编号不匹配 {key}')
            # Neither capture time-of-day nor the original directory belongs in the board.
            record.update(source=key + '.jpg', image_link='', capture=meta['capture'].split(' ')[0])
            lens = re.search(r'焦距\s*([\d.]+)\s*mm', meta['visible_or_use'])
            if lens:
                record['lens'] = lens[1] + ' mm'
            if preview_dir:
                preview = preview_dir / (key + '.jpg')
                check(preview.is_file() and not preview.is_symlink(), f'缺小样或使用了链接 {key}')
                with Image.open(preview) as im:
                    check(im.format == 'JPEG' and max(im.size) <= 1024,
                          f'{key} 仅可读取长边不超过 1024 的工作小样')
                    rgb = ImageOps.exif_transpose(im).convert('RGB')
                    rgb.thumbnail((640, 640), Image.Resampling.LANCZOS)
                    # Rebuild only image pixels and discard EXIF, embedded previews and ICC.
                    clean = Image.frombytes('RGB', rgb.size, rgb.tobytes())
                    record['preview'] = f'personal/{key}.jpg'
                    clean.save(out / record['preview'], format='JPEG', quality=80, optimize=True)
        else:
            check(re.fullmatch('[OTD](0[1-9]|10)', key), '意外的照片编号 ' + key)
            for field in ('source', 'image_link'):
                validate_link(record[field], HOSTS)
        result[key] = record
    write_csv(out / 'references.csv', list(result.values()))
    return result


def make_plan(plates):
    result = {}
    for line in (HERE / 'slate.txt').read_text(encoding='utf-8').splitlines():
        parts = line.split('#', 1)[0].split()
        if not parts:
            continue
        transition = None
        if len(parts) >= 3 and parts[-3] == 'hour-to':
            transition = (int(parts[-2]), float(parts[-1]))
            parts = parts[:-3]
        check(len(parts) >= 2 and len(parts) == (14 if parts[1] == '@' else 7), '错误分镜行 ' + line)
        name, bookmark, season, weather, hour, study, seconds, *pose = parts
        check(name not in result and study == ('1' if name.endswith('-grey') else '0'),
              f'分镜名称或材质标记有误 {name}')
        result[name] = (bookmark, int(season), int(weather), int(hour), int(study),
                        float(seconds), list(map(float, pose)), transition)
    keys = {f"plate-{p['id']}-{kind}" for p in plates for kind in ('grey', 'live')}
    check(keys == set(result), '分镜清单与机位说明不一致')
    return result


def verify_pose(row, expected):
    name = row['frame']
    bookmark, season, weather, hour, study, seconds, pose, transition = expected
    for k in ALIGN:
        if k not in ('bookmark', 'quality'):
            check(math.isfinite(float(row[k])), f'{name} 无效的 {k}')
    lon = 120.145 + float(row['eye_x']) / 96250.
    lat = 30.245 - float(row['eye_z']) / 110850.
    check(abs(float(row['longitude']) - lon) < 0.000002 and
          abs(float(row['latitude']) - lat) < 0.000002, f'{name} 相机地理坐标与局部坐标不符')
    direction = [float(row['dir_' + a]) for a in 'xyz']
    check(math.isclose(math.hypot(*direction), 1., abs_tol=0.00001),
          f'{name} 方向向量应归一化')
    check(0 < float(row['fov_y']) < 180 and 0 < float(row['near']) < float(row['far']),
          f'{name} 投影参数超界')
    end, elapsed = transition or (hour, 0.)
    check(0 <= end < 4 and 0 <= elapsed <= min(seconds, 10) and int(row['hour_from']) == hour and
          math.isclose(float(row['light_elapsed_s']), elapsed, abs_tol=1e-6), f'{name} 光线过渡与分镜不符')
    a = math.exp(-elapsed / 1.04)
    for i, period in enumerate(('noon', 'sunset', 'night', 'dawn')):
        weight = a * (hour == i) + (1. - a) * (end == i)
        check(math.isclose(float(row['light_' + period]), weight, abs_tol=1e-5),
              f'{name} {period} 光线权重与分镜不符')
    check((bookmark, weather, end, study) == (row['bookmark'], int(row['weather']),
          int(row['hour']), int(row['study'])), f'{name} 站点、天气、时刻或灰模开关不符')
    check(math.isclose(float(row['sim_s']), seconds, abs_tol=0.0001) and
          all(math.isclose(float(row[k]), float(i == season), abs_tol=0.00001)
              for i, k in enumerate(SEASON)), f'{name} 季节或模拟时间不符')
    if pose:
        eye = [float(row['eye_' + a]) for a in 'xyz']
        raw = [b - a for a, b in zip(pose[:3], pose[3:6])]
        target = [v / math.hypot(*raw) for v in raw]
        check(math.dist(eye, pose[:3]) < .001 and math.dist(direction, target) < .0001
              and abs(float(row['fov_y']) - pose[-1]) < .0001,
              f'{name} 自定义机位与分镜参数不符')


def verify_pair(a, b):
    check(a['study'] == '0' and b['study'] == '1', f"{a['frame']} 材质模式不符")
    for k in ALIGN:
        if k in ('bookmark', 'quality', 'seed'):
            same = a[k] == b[k]
        else:
            same = math.isclose(float(a[k]), float(b[k]), rel_tol=0, abs_tol=1e-6)
        check(same, f"{a['frame']} 和 {b['frame']} 的 {k} 不同，请重新导出")


def encode_frame(src, out, row):
    name = row['frame']
    candidates = [src / (name + ext) for ext in ('.png', '.ppm')]
    path = next((p for p in candidates if p.is_file()), None)
    check(path is not None, f'缺少 {name}.png 或 .ppm')
    check(not path.is_symlink(), f'请使用实际导出文件 {name}')
    dst = out / 'frames' / (name + '.png')
    with Image.open(path) as im:
        check(im.format == path.suffix[1:].upper() and im.mode in ('RGB', 'RGBA'),
              f'{name} 需要 RGB PNG 或 PPM')
        check(im.size == (int(row['width']), int(row['height'])), f'{name} 尺寸与机位清单不符')
        im.load()
        digest = hashlib.sha256(im.convert('RGB').tobytes()).hexdigest()
        if im.format == 'PNG':
            shutil.copyfile(path, dst)
        else:
            im.save(dst, format='PNG', compress_level=3)
    return digest


def compass(dx, dz):
    return round(math.degrees(math.atan2(dx, -dz)) % 360, 2) % 360


def describe(row, plate, anchors):
    x, z = float(row['eye_x']), float(row['eye_z'])
    yaw = compass(float(row['dir_x']), float(row['dir_z']))
    pitch = math.degrees(math.asin(max(-1., min(1., float(row['dir_y'])))))
    aspect = int(row['width']) / int(row['height'])
    hfov = 2 * math.degrees(math.atan(math.tan(math.radians(float(row['fov_y'])) / 2) * aspect))
    objects = []
    for key in plate['anchors']:
        obj = anchors[key]
        dx, dz = float(obj['x_m']) - x, float(obj['z_m']) - z
        objects.append(dict(id=key, distance=round(math.hypot(dx, dz), 1),
                            azimuth=compass(dx, dz)))
    plate.update(camera=dict(row, bearing=yaw, pitch=round(pitch, 2), hfov=round(hfov, 2)),
                 positions=objects)


def build(frames, atlas, out, previews):
    plates = parse_plates()
    plan = make_plan(plates)
    stations = unique(read_csv(frames / 'stations.csv'), 'frame', plan)
    for name, expected in plan.items():
        verify_pose(stations[name], expected)
    for p in plates:
        basename = 'plate-' + p['id']
        verify_pair(stations[basename + '-live'], stations[basename + '-grey'])
    refs = photos(atlas, previews, out)
    anchor_keys = {a for p in plates for a in p['anchors']}
    anchors = unique(read_csv(atlas / 'GeoAnchor.csv'), 'id', anchor_keys)
    for item in anchors.values():
        if item['map_link']:
            validate_link(item['map_link'], {'www.openstreetmap.org', 'openstreetmap.org'})
    fits = read_csv(atlas / 'PhotoFit.csv')
    matched = []
    (out / 'frames').mkdir()
    for p in plates:
        check(set([p['ref'], *p['related']]) <= set(refs), '机位引用未知照片 ' + p['id'])
        base = 'plate-' + p['id']
        live = stations[base + '-live']
        grey = stations[base + '-grey']
        check(encode_frame(frames, out, live) != encode_frame(frames, out, grey),
              f'{base} 实机和灰模像素完全相同')
        describe(live, p, anchors)
        p['fits'] = [f for f in fits if f['photo'] == p['ref'] and f['view'] == live['bookmark']]
        matched.extend(p['fits'])
    write_csv(out / 'stations.csv', [stations[k] for k in plan])
    write_csv(out / 'anchors.csv', list(anchors.values()))
    # The discussion of 1526 explicitly uses the early projection of the Broken Bridge.
    counter = next((r for r in fits if r['photo'] == '_K1A1526' and r['anchor'] == 'duan'
                    and r['view'] == 'xiling'), None)
    check(counter and float(counter['model_u']) > float(counter['width_px']) and
          counter['in_frame'] == '0', '请先复核 1526 原机位的断桥反例')
    if counter not in matched:
        matched.append(counter)
    write_csv(out / 'fits.csv', matched)
    for src in (atlas / 'NOTICE.md', HERE / 'slate.txt'):
        shutil.copyfile(src, out / src.name)
    dataset = dict(refs=refs, plates=plates, anchors=anchors, private=bool(previews))
    markup = (HERE / 'page.html').read_text(encoding='utf-8')
    check(markup.count('@@DATA@@') == 1, 'HTML 数据插槽异常')
    payload = json.dumps(dataset, ensure_ascii=False, allow_nan=False, separators=(',', ':'))
    (out / 'index.html').write_text(markup.replace('@@DATA@@', payload.replace('<', '\\u003c')),
                                    encoding='utf-8')
    with (out / 'SHA256SUMS').open('w', encoding='utf-8') as stream:
        for file in sorted(out.rglob('*')):
            if file.is_file() and file.name != 'SHA256SUMS':
                sha = hashlib.sha256(file.read_bytes()).hexdigest()
                stream.write(f'{sha}  {file.relative_to(out).as_posix()}\n')


def main():
    parser = argparse.ArgumentParser(description='桃花源·壶中西湖｜照片与取景')
    parser.add_argument('--frames', required=True, type=Path, help='含 stations.csv 和同名 PNG 或 PPM 的目录')
    parser.add_argument('--out', required=True, type=Path, help='新建目录或空目录')
    parser.add_argument('--atlas', type=Path, default=ATLAS, help='项目地理资料目录')
    parser.add_argument('--private-previews', type=Path, help='私用版专用，仅可指定已有的 _K1A*.jpg 小样目录')
    args = parser.parse_args()
    try:
        target = args.out.expanduser().resolve()
        check(not target.exists() or (target.is_dir() and not any(target.iterdir())),
              '输出位置已经包含文件。请指定新目录，以免混入旧图或个人预览。')
        target.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix='.westlake-', dir=target.parent) as temp:
            staged = Path(temp) / 'board'
            staged.mkdir()
            build(args.frames, args.atlas, staged, args.private_previews)
            staged.rename(target)
    except (ValueError, KeyError, TypeError, OSError, csv.Error) as exc:
        parser.error(str(exc))
    kind = '个人版，含 30 张去元数据的小样，请勿转发' if args.private_previews else '链接版，无实拍文件'
    print(f'{target / "index.html"}\n{kind} · 20 组机位 · 60 张照片说明')


if __name__ == '__main__':
    main()
