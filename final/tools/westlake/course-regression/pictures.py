"""Validate the app's P6 framebuffer output, and pack decimated RGB samples as PNG indexes."""
import hashlib
import struct
import zlib


def pixels(path, size=(960, 540)):
    with path.open("rb") as f:
        if (f.readline().strip() != b"P6" or tuple(map(int, f.readline().split())) != tuple(size)
                or f.readline().strip() != b"255"):
            raise ValueError(f"{path.name} 不是 {size} RGB8 P6")
        data = f.read()
    if len(data) != 3 * size[0] * size[1]:
        raise ValueError(f"{path.name} 的帧不完整")
    return data


def tile(rgb, size, stride=3):
    width, height = size
    result = bytearray(width * height * 3 // (stride * stride))
    for c in range(3):
        result[c::3] = b"".join(rgb[y * width * 3 + c:(y + 1) * width * 3:3 * stride]
                                 for y in range(0, height, stride))
    return result


def write_index(path, images, cols=3, width=320, height=180):
    def chunk(key, binary):
        return struct.pack(">I", len(binary)) + key + binary + struct.pack(">I", zlib.crc32(key + binary))
    rows = (len(images) + cols - 1) // cols
    padded = images + [bytes(3 * width * height)] * (rows * cols - len(images))
    raw = bytearray()
    for y in range(rows):
        for j in range(height):
            raw.append(0)
            for x in range(cols):
                raw.extend(padded[y * cols + x][3 * j * width:3 * (j + 1) * width])
    fmt = struct.pack(">IIBBBBB", cols * width, rows * height, 8, 2, 0, 0, 0)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", fmt) +
                     chunk(b"IDAT", zlib.compress(raw, 4)) + chunk(b"IEND", b""))


def catalog(frames, groups, size):
    result, sheets = {}, {}
    for name, paths in groups.items():
        for i in range(0, len(paths), 12):
            items = paths[i:i + 12]
            images = []
            for item in items:
                rgb = pixels(frames / item, size)
                images.append(tile(rgb, size))
                # 混合 RGB 分量，加快全帧采样。另在 A/B 分析中逐像素比较同一位置。
                channels = rgb[::29]
                result[item] = dict(rgb_sha256=hashlib.sha256(rgb).hexdigest(),
                                    levels=len(set(channels)), span=max(channels) - min(channels))
            sheet = f"index-{name}-{i // 12 + 1}.png"
            write_index(frames / sheet, images, min(3, len(items)))
            sheets[sheet] = items
    return result, sheets


def difference(path_a, path_b, size=(960, 540), region=(0., 0., 1., 1.)):
    """每四行、每四列抽一像素。任一通道相差超过 4/255 计为变化。"""
    a, b = pixels(path_a, size), pixels(path_b, size)
    w, h = size
    l, t, r, bottom = region
    count = changed = total = 0
    for y in range(int(t * h), int(bottom * h), 4):
        for x in range(int(l * w), int(r * w), 4):
            k = 3 * (y * w + x)
            red, green, blue = (abs(a[k + j] - b[k + j]) for j in (0, 1, 2))
            changed += max(red, green, blue) > 4
            total += red + green + blue
            count += 1
    return dict(changed_pct=round(100 * changed / count, 4), mae=round(total / (3 * count), 4), samples=count)


def centre_stats(path):
    """花瓣或单字近景中央 20% × 69% 窗口，x、y 隔 3 像素采样。"""
    rgb = pixels(path)
    points = [rgb[i:i + 3] for y in range(87, 459, 3) for x in range(386, 575, 3)
              for i in (3 * (y * 960 + x),)]
    brightness = sorted(sum(p) / 3 for p in points)
    n = len(points)
    red = sum(r > 1.6 * max(g, b) and r > g + 20 for r, g, b in points)
    return dict(rgb_mean=round(sum(brightness) / n, 2), red_pct=round(100 * red / n, 2),
                p95_minus_p05=round(brightness[int(n * .95)] - brightness[int(n * .05)], 2))
