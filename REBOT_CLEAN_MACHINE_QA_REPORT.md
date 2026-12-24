# Installation QA | clean-machine gate BLOCKED

Workstation x64 Windows, disposable profiles only; same OS, drivers and developer tools. No clean VM claim. Local logs relative to bin/final-stage-x77mr5_y. No user settings or installed projects used as fixtures.

| Evidence | Observation |
|---|---|
| reviewed-build.log and managed-tools.log | Incremental MSVC /Brepro, editor 69.14 s, release template 69.04 s; managed editor tools compiled with no warnings/errors. |
| review-physics.log | 15 scene tests passed including D6 reversal and 384 launches. |
| vulkan-export.log | New export launched. Managed runtime loaded; contacts, ENet loopback, 2D, inspector (3.5), asset references and undo/redo passed. GPU path reported 4096 objects, 1765 visible, three readbacks. Original and standalone image queues produced eight frames each, byte-identical repeated frames at the 47/48 camera cut. |
| hub-final.log | 19 checks passed against extracted private build, including restart, Unicode path, read-only ACL, missing directory, corrupted settings backup and recovery. |
| upgrade.log | Ran previous local 7b4deee3a Hub with a disposable profile, copied its editor_data to the isolated new install and started cab7ac004. Custom font size 17, location with accented name and spaces and favorite survived. All 27 original example file hashes unchanged. Extracted standalone player started, native body result and runtime checks passed. No in-place installer or rollback tested. |
| soak.log and soak-engine.log | Extracted Relay headless, max 60 fps, quit after 10800 frames. Process exited 0, last sample at 181 s: CPU 10140.625 ms, working set 133492736 bytes, private memory 81465344 bytes. At 4 s: 127025152 and 75808768 bytes. Memory grew during this short test. No crash; cannot certify absence of leaks or sustained GPU/audio load. |
| package.log | Four checksum-verified private archives. A deliberately truncated copy of the SDK ZIP was rejected with digest mismatch. Originals reverified. Not an updater rollback test. |

Open: provision a clean installation machine without a preexisting developer SDK; validate missing runtimes, actual installer, project operations, update interruption, reinstallation, rollback, cache/asset migration and long-duration interactive load. No stable installation certification.
