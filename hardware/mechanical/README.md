# TPOD Enclosure Files

This directory is the release location for the printable TPOD enclosure.

Expected structure:

```text
hardware/mechanical/
├── source/
├── export/
│   └── stl/
└── notes/
```

The printable candidate has been copied into the public-release worktree under
a clear name, while the original file remains unchanged:

- `export/stl/tpod-enclosure-print-set-candidate.stl`

It remains a candidate until matched to the physical working enclosure. The
final release name must identify the compatible PCB revision. The editable
Blender candidate is intentionally not tracked yet because its metadata embeds
a creator-local filesystem path and the reviewed copy does not match the hash
of the later `ma2.blend` supplied by the creator.

## Candidate File Audit

Audited on 2026-08-01 without modifying the source files.

### Manufacturing STL candidate

- Current filename: `mamamamam_clean_JLCPCB_mm.stl`
- Size: 38,666,484 bytes
- SHA-256:
  `20a1b42cb0cbbfcdeb5075f4df7caf2b60f6c97ad0ae5be00daafd82243814f8`
- Binary STL with 773,328 triangles
- Overall bounds: approximately 125.723 × 76.844 × 29.633 mm
- Five disconnected components, all watertight and winding-consistent
- No zero-area faces found in the audit

The five components appear, from their dimensions, to be two enclosure pieces
and three button-sized pieces. Confirm that interpretation visually and with the
physical assembly before release.

This voxel-remeshed STL is suitable as a manufacturing candidate because it is
closed, but its dense mesh is difficult to edit. Rename it descriptively and
record its compatible hardware revision before publishing. Consider providing
separate body, cover, and button STL exports in addition to the combined print
set.

### Editable Blender candidate — withheld pending cleanup

- Current filename: `ma2.blend`
- Saved with Blender 4.04; opened successfully with Blender 4.4.3
- Audited public-worktree copy size: 2,588,156 bytes
- SHA-256:
  `8f9c35c1a7ab9c1d1510c811ef96e39cad0593f09ae2462b1b4c5f6b792e8a1d`
- Five mesh objects
- Four objects are closed in the base mesh audit
- One enclosure-sized object has 437 non-manifold edges, including 123 boundary
  edges
- No linked libraries or packed images were found, but binary inspection found
  an embedded creator-local filesystem path

The later creator-supplied `ma2.blend` is 2,493,668 bytes with SHA-256
`c9b1ebafa531bbef6626ed2a84be9f8e6f5dddfb1b811524f5ebfc0f49c70c6c`.
Because the two files are not identical, neither is published as the canonical
editable source yet.

The `.blend` file is the practical editing source, but it is not yet a clean
manufacturing mesh or a privacy-clean release asset. Remove embedded local
paths, select the intended version, repeat the topology audit, and then publish
it with its exact checksum.

### Size comparison with the editable source

The previously observed apparent difference of about 1.7 mm came from comparing
axis-aligned bounding boxes after the parts had been rotated differently. It was
not a real scale change. Oriented bounding-box dimensions show that the outside
sizes are effectively unchanged:

| Component | Blender oriented size (mm) | Voxel STL oriented size (mm) | Largest outside-size change |
| --- | --- | --- | ---: |
| Enclosure piece A | 71.501 × 59.279 × 29.518 | 71.494 × 59.279 × 29.518 | 0.007 mm |
| Enclosure piece B | 59.209 × 59.204 × 28.697 | 59.212 × 59.195 × 28.697 | 0.009 mm |
| Button sample | 11.618 × 11.515 × 10.481 | 11.611 × 11.517 × 10.479 | 0.007 mm |

The voxel remesh therefore preserved overall size to roughly 0.01 mm in this
comparison. It did change topology and surface detail: the dense STL closes all
five components, while the editable Blender source still has a non-manifold
enclosure object. Approximate mesh volume changed by about +0.9% to +1.1% for
the enclosure pieces. A sampled surface comparison also found that most surfaces
remain close, while localized repaired/filled regions can differ by several
millimetres. Fit-critical tabs, slots, and holes therefore still require a
physical test even though the outside dimensions match. These mesh comparisons
are release checks, not manufacturing metrology.

## Recommended Edit and Export Workflow

1. Duplicate the `.blend` file and keep the original candidate unchanged.
2. Make dimensional or feature edits in the editable mesh.
3. Check the LCD tabs, button fits, connector openings, microphone port,
   key-reel hole, and PCB/battery clearances.
4. Repair non-manifold geometry where practical.
5. Apply a voxel remesh to a duplicate intended for manufacturing export. Keep
   the editable pre-remesh object because voxel output is difficult to revise.
6. Use a voxel size fine enough to preserve the LCD tabs and fit-critical holes;
   record that voxel size in the release notes.
7. Export in millimetres, then verify dimensions, component count, watertight
   status, face orientation, and test fit.
8. Give the files release names such as `tpod-body-rX.Y.stl`,
   `tpod-cover-rX.Y.stl`, and `tpod-button-rX.Y.stl` rather than publishing the
   working filenames.

## Printing

- Use the released STL files at 100% scale.
- The working enclosure was manufactured in SLS nylon.
- Record material, orientation, supports, and any scaling or tolerance changes
  in the release notes.
- Remove loose powder/support material and sharp edges before assembly.

## LCD Fit and Retaining Tabs

The LCD opening has three separate retaining tabs. Test-fit the display without
forcing it. If the fit is too tight, find the hole used for the retractable key
reel and keep the tab pointing toward that hole. Carefully trim only the other
two tabs until the LCD sits flat.

After checking display orientation and flex-cable clearance, secure the LCD at
the outer rim with a very small amount of cyanoacrylate or another
plastic-compatible adhesive. Keep adhesive and fumes away from the visible
display surface, connector, and flex cable. Let the adhesive cure fully before
installing the battery or closing the enclosure.

## Release Checklist

- [ ] Confirm the audited combined STL is the exact physical print used by the
  working TPOD.
- [ ] Body STL selected and given a descriptive filename.
- [ ] Cover STL selected and given a descriptive filename.
- [ ] Three button components identified and exported/documented.
- [ ] Editable Blender/CAD source checked for redistributable third-party assets.
- [ ] Non-manifold Blender object repaired or clearly marked as known source
  geometry.
- [ ] Voxel-remesh size recorded.
- [ ] Compatible PCB revision stated.
- [ ] Print material and orientation documented.
- [ ] LCD-tab close-up or annotated render included.
- [ ] License and source attribution included.

Default license: CERN-OHL-P-2.0, unless a file states otherwise.
