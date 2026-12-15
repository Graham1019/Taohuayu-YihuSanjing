"""CPU diagnostic regression tests. All malformed inputs stay in a temporary directory."""
import hashlib
import json
import os
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile


def require(condition, details):
    # 显式判断不会被 python -O 删除，包括输入保护和测试前置条件。
    if not condition:
        raise AssertionError(details)


def main():
    if len(sys.argv) != 4:
        raise SystemExit("Usage: python geometry_check_failures.py diagnostic model.glb anchors.txt")
    exe, model, anchors = [pathlib.Path(p).resolve(strict=True) for p in sys.argv[1:]]
    original_model = model.read_bytes()
    original_anchors = anchors.read_bytes()
    results = []

    def run(name, model_path=model, anchor_path=anchors, expected=None, *, command=None, cwd=None, env=None):
        if command is None:
            command = [str(exe), str(model_path), str(anchor_path)]
        # Windows CreateProcess does not use the child env's PATH to find the
        # executable. Resolve that PATH explicitly, keeping the original argv[0]
        # so this still tests bare-name invocation with absolute asset arguments.
        executable = None
        if os.name == "nt" and env is not None and pathlib.Path(command[0]).name == command[0]:
            executable = shutil.which(command[0], path=env["PATH"])
            require(executable is not None, (name, "Executable missing from test PATH"))
        result = subprocess.run(command, executable=executable, cwd=cwd, env=env,
                                capture_output=True, encoding="utf-8", timeout=30)
        output = result.stdout + result.stderr
        if expected is None:
            require(result.returncode == 0 and "status=PASS" in output, (name, result.returncode, output))
            for field in ["Assimp version=6.0.5", "meshes=1", "vertices=28835", "indices=120000",
                          "triangles=40000", "Calculated signature=fb6b52c057cb5717",
                          "Anchor configuration validated: count=15",
                          "Anchor IDs=" + ",".join(str(i) for i in range(1, 16))]:
                require(field in output, (name, "Missing expected diagnostic field", field, output))
        else:
            require(result.returncode == 1 and expected in output and "status=PASS" not in output,
                    (name, result.returncode, output))
        results.append(name)
        print(f"PASS {name}: exit={result.returncode}")
        if expected is not None:
            print(next(line for line in output.splitlines() if line.startswith("Geometry check FAILED:")))

    with tempfile.TemporaryDirectory(prefix="cg-geometry-tests-") as directory:
        root = pathlib.Path(directory)
        run("valid input", model, anchors)
        run("default mode", command=[str(exe)])
        path_env = dict(os.environ)
        path_env["PATH"] = str(exe.parent) + os.pathsep + path_env.get("PATH", "")
        run("PATH explicit absolute paths from another cwd", command=[exe.name, str(model), str(anchors)],
            cwd=root, env=path_env)
        run("invalid argument count one", expected="Usage:", command=[str(exe), str(model)])
        run("invalid argument count three", expected="Usage:",
            command=[str(exe), str(model), str(anchors), "extra"])
        missing = root / "missing.glb"
        run("missing GLB", missing, anchors, "Tree model not found")
        bad_model = root / "invalid.glb"
        bad_model.write_bytes(b"not a GLB")
        run("invalid GLB", bad_model, anchors, "Tree model loading failed")
        run("missing anchors", model, root / "missing.txt", "Cannot open anchor configuration")
        lines = original_anchors.decode("utf-8").splitlines()

        def config(name, content, error):
            path = root / (name.replace(" ", "_") + ".txt")
            path.write_text(content, encoding="utf-8")
            run(name, model, path, error)

        config("invalid schema", "INVALID_HEADER\n", "schema/geometry signature mismatch")
        config("invalid anchor entry", lines[0] + "\n1 invalid\n", "Malformed/duplicate anchor entry")
        altered = list(lines)
        altered[0] = "TREE_ANCHORS_V1 0000000000000000"
        config("header signature mismatch", "\n".join(altered), "schema/geometry signature mismatch")
        for label, field, value, error in [
            ("invalid mesh reference", 1, "999999", "mesh index invalid"),
            ("invalid triangle reference", 2, "999999", "triangle index invalid"),
            ("invalid barycentric weights", 3, "2", "Invalid anchor barycentric weights"),
        ]:
            altered = list(lines)
            row = altered[1].split()
            row[field] = value
            altered[1] = " ".join(row)
            config(label, "\n".join(altered), error)
        config("incorrect anchor count", "\n".join(lines[:-1]), "Expected 15 anchors")
        altered = list(lines)
        row = altered[-1].split()
        row[0] = "18"
        altered[-1] = " ".join(row)
        config("incorrect anchor IDs", "\n".join(altered), "Expected anchor IDs 1 through 15")
        config("duplicate anchor ID", "\n".join(lines + [lines[1]]), "Malformed/duplicate anchor entry")

        # Change one finite position in a TEMPORARY valid GLB, not its header/signature text.
        # The production importer and production FNV algorithm must detect the actual geometry difference.
        changed = bytearray(original_model)
        json_size, json_type = struct.unpack_from("<II", changed, 12)
        require(json_type == 0x4E4F534A, "Expected GLB JSON chunk")
        document = json.loads(changed[20:20 + json_size].decode("utf-8"))
        bin_header = 20 + json_size
        _, bin_type = struct.unpack_from("<II", changed, bin_header)
        require(bin_type == 0x004E4942, "Expected GLB BIN chunk")
        primitive = document["meshes"][0]["primitives"][0]
        accessor = document["accessors"][primitive["attributes"]["POSITION"]]
        require(accessor["componentType"] == 5126 and accessor["type"] == "VEC3", "Expected float VEC3 positions")
        view = document["bufferViews"][accessor["bufferView"]]
        require(view.get("buffer", 0) == 0, "Expected embedded GLB buffer")
        offset = bin_header + 8 + view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
        x, = struct.unpack_from("<f", changed, offset)
        struct.pack_into("<f", changed, offset, x + 0.001)
        changed_model = root / "changed_geometry.glb"
        changed_model.write_bytes(changed)
        run("actual imported geometry mismatch", changed_model, anchors, "Imported geometry signature mismatch")

    require(model.read_bytes() == original_model, "Source model changed during tests")
    require(anchors.read_bytes() == original_anchors, "Authoritative anchors changed during tests")
    for path, data in [(model, original_model), (anchors, original_anchors)]:
        print(f"Protected input unchanged: {path.name} SHA256={hashlib.sha256(data).hexdigest()}")
    print(f"All {len(results)} CPU diagnostic cases passed; temporary inputs removed.")


if __name__ == "__main__":
    main()
