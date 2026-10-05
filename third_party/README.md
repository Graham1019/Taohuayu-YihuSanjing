# Third-party sources

## GLAD

- Source: https://github.com/Dav1dde/glad
- Version: v0.1.36 (GLAD 1 API), commit `1ecd45775d96f35170458e6b148eb0708967e402`.
- Configuration: C generator, OpenGL 3.3 Core, no extensions, packaged specification (`--reproducible`), no built-in platform loader (`--no-loader`).
- Loading: `gladLoadGLLoader` receives `glfwGetProcAddress`; no global GLAD installation is needed.
- Generated files: `glad/src/glad.c`, `glad/include/glad/glad.h`, `glad/include/KHR/khrplatform.h`.
- Licensing: upstream composite license is preserved in `glad/LICENSE`; GLAD source is MIT, specification licensing and Khronos header notices are preserved there and in the generated headers.

Generation command, executed from the upstream v0.1.36 checkout (OUT is the destination directory):

```sh
python3 -m glad --profile core --api gl=3.3 --generator c --extensions '' --reproducible --no-loader --out-path OUT
```

Python and the upstream generator are not needed to build this project.


## stb_image

- Upstream: https://github.com/nothings/stb
- Header version: stb_image v2.30.
- Pinned commit: `2c980bb59875b0d32144a71867fbdebb2f77cd20`.
- File: `stb/stb_image.h`; sole implementation TU: `src/stb_image_impl.cpp`.
- Official raw GitHub download timed out; the complete header and LICENSE were fetched from jsDelivr's mirror of exactly the pinned GitHub commit:
  https://cdn.jsdelivr.net/gh/nothings/stb@2c980bb59875b0d32144a71867fbdebb2f77cd20/stb_image.h
- License: upstream offers MIT or public-domain/Unlicense; this project uses the MIT option. Full upstream license is preserved at `stb/LICENSE`, and header notices are retained.
- No system stb package or generator is required to build.
