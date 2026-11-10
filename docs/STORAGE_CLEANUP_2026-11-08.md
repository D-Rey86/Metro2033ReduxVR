# Local storage cleanup — November 8, 2026

Dustin authorized reducing the project's disk use as much as possible without
damaging the project. This maintenance changed storage, not mod behavior. The
installed build remains candidate20 from the
[video settings handoff](VIDEO_SETTINGS_COMPATIBILITY_2026-11-08.md). Quality
preset support remains deferred; this task did not resume it.

## Result

Observed free space on D: increased from **92.2 GiB to about 343 GiB**, a net gain
of approximately **250 GiB** (269 GB). Volume free space can also change through
unrelated system activity, so these are observed endpoints, not a claim that
filesystem accounting equals the sum of file lengths.

The final read-only scan found:

| Measurement | Result |
| --- | ---: |
| Files | 419,367 |
| Logical size, counting every hardlink path | 492.8 GiB |
| Logical size of distinct file identities | 400.2 GiB |
| Distinct stored file data, including compression | **214.1 GiB** |
| Stored data also linked from outside this checkout | 7.8 GiB |
| Scan read errors | 0 |

Stored bytes were measured with `GetCompressedFileSizeW`, grouping NTFS file
identities so hardlinks were counted once. Filesystem metadata and cluster slack
are separate. Explorer's ordinary **Size** represents the uncompressed view and
counts linked aliases repeatedly; it does not measure how much more room this
project currently occupies. Use volume free space and compression-aware
measurements for storage decisions.

## What changed

- Removed **15,895 compiler intermediates**, totaling 77.06 GiB of file lengths:
  verified COFF `.obj` files, `.iobj`, `.ipdb`, and the other explicitly inventoried
  generated compiler files. Finished DLL/PDB pairs were excluded. Two Wavefront
  model `.obj` files were identified and retained. Each deletion used an exact
  file list, checked workspace boundaries, inspected reparse ancestors and
  rechecked file metadata; no recursive directory deletion was used.
- Removed **6,902 Python cache files**, totaling 154.5 MiB, only where the matching
  original `.py` source exists. Source files remain intact.
- Applied Windows transparent **LZX file compression** to suitable cold captures,
  historical binaries/symbols, dumps and other offline data. The main pass checked
  7,352 files / 302.6 GiB; the additional pass checked 3,626 files / 35.7 GiB.
  Both passes together reduced reported stored data by about 185.9 GiB, plus
  183 MiB from the initial compression trials. These per-file accounting figures
  are distinct from the observed net volume-free-space increase above.
- Tested the remaining large image formats rather than assuming their extensions
  described their storage. Several `.png` files actually have BMP headers and
  uncompressed bitmap payloads. Three sampled files shrank by 56–98% without any
  byte changes. They keep their original filenames, formats and paths.
- Restored uncompressed storage for 728 files in the additional pass where
  compression did not help. No image was re-encoded or reduced in resolution.

Every compressed file has before/after SHA-256 verification, and its original
length, last-write timestamp and file identity were preserved. Files remain
directly readable at their original paths: no extraction or analysis-script path
changes are required. Compression is local filesystem storage, not a new runtime
feature or a new dependency in the distributed mod.

The main pass encountered a transient Windows lock when replacing its progress
JSON. That caused the wrapper to exit with a reporting error after its queued
file work finished. The complete verified journal was checked against the entire
plan: all 7,352 planned files are present exactly once, including the capture
named in that reporting error. No content verification failed. Status-write
retry was added before the additional pass, which finished normally with no
errors. Original error/status records are retained; the reporting error was not
treated as a data failure or hidden by a new baseline.

## Preserved and verified

Before adding these maintenance notes, all **1,310 pre-existing source files**
and all **96 protected paths** matched their pre-cleanup SHA-256 hashes. The
protected paths include installed candidate20, the candidate14 rollback pair,
the isolated launcher pin, required embedded asset inputs, personal saves and
settings, and normal VR configuration. All 48 required embedded build assets
were verified during the task. The subsequent source-tree edits are limited
to this document and storage guidance in `AGENTS.md` and `BUILDING.md`.

Current/rollback DLLs and PDBs, historical finished DLL/PDB pairs, unique capture
evidence, source snapshots, scripts, metadata and build inputs remain available.
Files shared by hardlinks outside the project were excluded from compression.
The entire parked Next-Gen tree and its external archive, profiles and installs
were excluded from maintenance. No game, VR runtime or desktop app was launched,
no user session was closed, and no source or runtime change was installed.
No background compression service or scheduled cleanup was added. No commit,
publication or account reset was performed.

## Maintenance records and future use

Detailed local records are in `Builds/storage-cleanup-20261108`:

- `intermediates-approved.csv`, `intermediates-removed.jsonl` and
  `python-caches-removed.jsonl`: exact removed file lists.
- `compression-plan.json`, `compression-verified.jsonl`, and their
  `compression-extra-*` counterparts: per-file hashes and storage measurements.
- `primary-verification.json`, `operations-summary.json`,
  `source-and-protected-verification.json`, `storage-after.json` and the original
  reporting-error records: completion and accounting evidence.
- `audit-before.json.gz`: original full inventory; source/protected hash snapshots
  and the bounded, private maintenance scripts are beside it.

Do **not** delete all of `Builds`, or run an unrestricted ignored-file purge.
`Builds/manual-reload-assets` is the default source of embedded build resources;
other subdirectories hold unique game-derived assets, accepted rollback pairs,
source snapshots, private tooling and investigation evidence absent from Git.

After a future build is verified and its exact DLL/PDB pair and receipts are
sealed, remove its regenerable object/incremental outputs rather than accumulating
another full compiler directory. Preserve the source, build switches and required
asset inputs needed to reproduce it. Compress closed-session captures after their
verification; do not add compression work to gameplay/render callbacks or change
active installed runtime files merely to save space. Keep complete evidence for
unresolved issues and measured regression baselines.

Windows `compact /U /EXE <exact-file>` can reverse this local storage compression
if needed, with enough free space for that file. Whole-tree expansion would use
substantial space and should be planned first. A normal Windows file copy reads
the original bytes. The private maintenance scripts are task records, not a
blanket authorization to rerun deletion against a changed checkout.
