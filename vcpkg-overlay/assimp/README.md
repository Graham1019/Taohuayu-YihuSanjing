# HW1 Assimp 6.0.5 overlay

`portfile.cmake`, `vcpkg.json` and `build_fixes.patch` originate from microsoft/vcpkg
commit `bf19794383e8fb95eba5aa553235bc8ec2271688`, `ports/assimp` (MIT licensed).
The only portfile change adds `deterministic-vector-math.patch`.

The HW1 anchor format hashes the exact ordered IEEE float bits of imported positions
and normals, as well as indices. On native MSVC x64, unmodified Assimp 6.0.5 produces
`f954c61c132a8f04`, whereas the authoritative mesh requires `fb6b52c057cb5717`.
Both imports contain 28,835 vertices and 40,000 triangles.

The patch makes the vector matrix products and squared length use explicit
`std::fma`, reproducing the arithmetic rounding used by the authoritative geometry.
It does not change the GLB, anchors, postprocessing flags, mesh order, signature
algorithm, expected signature, or validation checks. It does not enable `/fp:fast`
or require AVX/FMA CPU instructions; the C++ runtime provides `std::fma` semantics.

The project-level `vcpkg-configuration.json` selects this overlay for both local
manifest installation and the existing Windows workflow. Retain this overlay when
building the distribution; replacing its DLL with stock Assimp will invalidate the
authoritative signature. This is tested against HW1's asset, not a promise of
bitwise equivalence for arbitrary Assimp scenes or every platform.

See `docs/windows/w1_build_validation.md` for the investigation and native results.
