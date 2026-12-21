"""Raw photo, framebuffer and CSV readers for the project's lossless image formats."""
import csv
import hashlib
import struct
import zlib

SIZE = (1920, 1080)
AXES = "spring summer autumn winter".split()
COVER = "cover_clear cover_rain cover_fog cover_snow".split()
LIGHT = "light_noon light_dusk light_night light_dawn".split()
POSE = "eye_x eye_y eye_z dir_x dir_y dir_z fov focus aperture camera_mode".split()
VESSEL = "aboard boat_m vessel_m_s".split()
SKY = ["weather", "hour", "wetness", "snowpack", "breeze_m_s", "wind_travel_m", "extinction"] + COVER + LIGHT
CLOCK = ["sim_s", "bloom_s", "season_progress"] + AXES
LAKE = POSE + VESSEL + SKY + CLOCK + ["site", "wind_x", "wind_z", "bell_s", "lake_rings", "msaa", "shadow_size"]


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def rows_of(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        for row in csv.DictReader(f):
            yield {k: v if k == "bookmark" else float(v) for k, v in row.items()}


def png_rgb(path):
    blob = path.read_bytes()
    if blob[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path.name} 文件头损坏")
    i, size, pending = 8, None, bytearray()
    while i < len(blob):
        n, tag = struct.unpack_from(">I4s", blob, i)
        block = blob[i + 8:i + 8 + n]
        crc, = struct.unpack_from(">I", blob, i + 8 + n)
        if crc != zlib.crc32(tag + block):
            raise ValueError(f"{path.name} CRC 失配")
        if tag == b"IHDR":
            size = struct.unpack_from(">II", block)
            if size != SIZE or block[8:] != bytes([8, 2, 0, 0, 0]):
                raise ValueError(f"{path.name} 不符合 RGB8 1920×1080")
        if tag == b"IDAT":
            pending.extend(block)
        i += n + 12
        if tag == b"IEND":
            break
    if i != len(blob) or size != SIZE or tag != b"IEND":
        raise ValueError(f"{path.name} PNG 缺尾或尺寸异常")
    raw = zlib.decompress(pending)
    step = SIZE[0] * 3 + 1
    if len(raw) != step * SIZE[1] or any(raw[::step]):
        raise ValueError(f"{path.name} 非程序输出的逐行未滤波 PNG")
    return b"".join(raw[j + 1:j + step] for j in range(0, len(raw), step))


def ppm_rgb(path):
    with path.open("rb") as f:
        if (f.readline().strip() != b"P6" or tuple(map(int, f.readline().split())) != SIZE
                or f.readline().strip() != b"255"):
            raise ValueError(f"{path.name} 非 1920×1080 P6")
        rgb = f.read()
    if len(rgb) != 3 * SIZE[0] * SIZE[1]:
        raise ValueError(f"{path.name} 缺少像素")
    return rgb


def sha(rgb):
    return hashlib.sha256(rgb).hexdigest()


def compare(rgb, other):
    mismatch = total = maximum = 0
    if rgb != other:
        for a, b in zip(rgb, other):
            if a != b:
                diff = abs(a - b)
                mismatch += 1
                total += diff
                maximum = max(maximum, diff)
    return dict(exact=rgb == other, channels_changed=mismatch, max_error=maximum,
                mean_abs_error=round(total / len(rgb), 9), original_rgb_sha256=sha(rgb),
                restored_rgb_sha256=sha(other))


def state_diff(a, b, fields=LAKE):
    return {k: [a[k], b[k]] for k in fields if a[k] != b[k]}


def profile_errors(d, row):
    fields = dict(eye_m=["eye_" + x for x in "xyz"], forward=["dir_" + x for x in "xyz"],
                  season_weights=AXES, weather_weights=COVER, light_weights=LIGHT)
    scalar = dict(vertical_fov_degrees="fov", focus_m="focus", aperture="aperture", time_s="sim_s",
                  bloom_s="bloom_s", season_progress="season_progress", west_lake_seed="seed",
                  sky_id="weather", time_of_day_id="hour", wetness="wetness", snowpack="snowpack",
                  mean_wind_m_s="breeze_m_s", extinction_scale="extinction", vessel_m="boat_m",
                  vessel_speed="vessel_m_s", samples="msaa", bell_age_s="bell_s")
    errors = {}
    for key, names in fields.items():
        if len(d[key]) != len(names):
            errors[key] = "长度异常"
            continue
        for j, name in enumerate(names):
            if abs(d[key][j] - row[name]) > .00006:
                errors[name] = [d[key][j], row[name]]
    for key, name in scalar.items():
        if abs(d[key] - row[name]) > .00006:
            errors[key] = [d[key], row[name]]
    for key, value in [("place", "westlake"), ("size", [int(row["width"]), int(row["height"])]),
                       ("last_bookmark", row["bookmark"]), ("aboard", bool(row["aboard"])),
                       ("walking", row["camera_mode"] == 2)]:
        if d[key] != value:
            errors[key] = [d[key], value]
    if len(d["ripples_x_z_age_strength"]) != row["lake_rings"]:
        errors["lake_rings"] = [len(d["ripples_x_z_age_strength"]), row["lake_rings"]]
    if abs(d["advection_m"][2] - row["wind_travel_m"]) > .0001:
        errors["advection_m"] = [d["advection_m"][2], row["wind_travel_m"]]
    return errors


def make_index(frames, marks):
    """Lossless PNG of every fourth RGB pixel, three frames per row."""
    def chunk(name, payload):
        return struct.pack(">I", len(payload)) + name + payload + struct.pack(">I", zlib.crc32(name + payload))
    paths = []
    order = list(marks)
    for offset in range(0, len(order), 12):
        group = order[offset:offset + 12]
        cols, rows = 3, (len(group) + 2) // 3
        width, height = SIZE[0] // 4, SIZE[1] // 4
        lines = [bytearray(width * cols * 3 + 1) for _ in range(height * rows)]
        for k, mark in enumerate(group):
            image = ppm_rgb(frames / "stills" / f"{mark}.ppm")
            x, y = k % cols * width, k // cols * height
            for row in range(height):
                j = row * SIZE[0] * 4 * 3
                for channel in range(3):
                    lines[y + row][1 + 3*x + channel:1 + 3*(x + width):3] = image[j + channel:j + 3*SIZE[0]:12]
        hdr = struct.pack(">IIBBBBB", cols * width, rows * height, 8, 2, 0, 0, 0)
        name = "visit-" + str(len(paths) + 1) + ".png"
        (frames / name).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", hdr) +
                                   chunk(b"IDAT", zlib.compress(b"".join(lines), 4)) + chunk(b"IEND", b""))
        paths.append((name, group))
    return paths
