# Tree anchor format V1

Checkpoints 3B-1 and 3B-2 are verified. Fifteen user-authored anchors (IDs 1–15) were visually checked after restart.

`tree_anchors.txt` is the reviewed final configuration (15 entries, human reviewed).
`anchor_candidates.txt` is an authoring export written only beside the executable in runtime assets.
Rebuilding copies source assets but does not promote a candidate export to final anchors.

Header: `TREE_ANCHORS_V1 <ordered-geometry-signature>`
Each remaining line: `id meshIndex triangleIndex alpha beta gamma hintX hintY hintZ`
All geometry values are in the imported tree local space, after PreTransformVertices.
Mesh indices follow the retained triangle mesh order; triangle indices follow imported index triples.
Position and normal are regenerated from geometry, not stored as independent authoritative values.
Hint is projected onto the interpolated surface tangent plane, then normalized.

The signature is FNV-1a over ordered mesh counts, position/normal float bits, and triangle indices.
It is a stale-reference detector, not a cryptographic asset hash. If an importer version, flags,
geometry or order changes the signature, reject the configuration and re-author/revalidate.
Malformed entries, duplicate/zero IDs, invalid triangles/weights, degenerate surfaces,
opposed normals and parallel direction hints are rejected.

Current imported geometry signature: fb6b52c057cb5717.
The original GLB SHA-256 and provenance remain in assets/ATTRIBUTION.md.
