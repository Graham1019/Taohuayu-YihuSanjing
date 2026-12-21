"""独立抽读运行包中的 spring.stone，用真实三角形边验证凹刻。"""
import collections
import hashlib
import math
import struct


def measure(path):
    data = path.read_bytes()
    magic, n, m, checksum = struct.unpack_from("<8sIII", data)
    if magic != b"GROVEST1" or m != (n - 2) * 6 or len(data) != 20 + 16 * n + 4 * m:
        raise ValueError("spring.stone 尺寸或格式异常")
    actual = 2166136261
    for byte in data[20:]:
        actual = ((actual ^ byte) * 16777619) & 0xffffffff
    vertices = list(struct.iter_unpack("<ffff", data[20:20 + n * 16]))
    if any(not all(map(math.isfinite, p)) or not 0 <= p[3] < .02801 for p in vertices):
        raise ValueError("spring.stone 坐标或槽深异常")
    directed = collections.Counter()
    for a, b, c in struct.iter_unpack("<III", data[20 + n * 16:]):
        directed.update(((a, b), (b, c), (c, a)))
    manifold = all(i != j and paired == 1 and directed[j, i] == 1
                   for (i, j), paired in directed.items())
    groups = []
    for char, centre_y in zip("桃花源", (2.32, 1.60, .88)):
        depths = [d * 1000 for x, y, z, d in vertices if abs(y - centre_y) < .36 and d > 0]
        slopes = []
        for i, j in directed:
            x, y, z, d = vertices[i]
            X, Y, Z, D = vertices[j]
            # 仅比较同一字里相距不超过 2 厘米、标注深度相差至少 3 毫米的相邻点。
            # 若 d 增大，真实 z 应当相应减小。只有标量、没有凹面的资源无法通过。
            if (abs(y - centre_y) < .36 and abs(Y - centre_y) < .36 and
                    D - d >= .003 and math.hypot(x - X, y - Y) < .020):
                slopes.append((z - Z) / (D - d))
        groups.append(dict(glyph=char, cut_vertices=len(depths), peak_mm=round(max(depths, default=0), 3),
                           shallow_0_5=sum(d < 5 for d in depths), medium_5_15=sum(5 <= d < 15 for d in depths),
                           deep_15_28=sum(d >= 15 for d in depths), tested_edges=len(slopes),
                           correct_z_fraction=round(sum(.7 < x < 1.3 for x in slopes) / max(1, len(slopes)), 5)))
    return dict(sha256=hashlib.sha256(data).hexdigest(), checksum_ok=actual == checksum, vertices=n,
                triangles=m // 3, edge_pairing_ok=manifold, total_cut=sum(v[3] > 0 for v in vertices),
                height_m=round(max(v[1] for v in vertices) - min(v[1] for v in vertices), 3), groups=groups)
