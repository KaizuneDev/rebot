# Release trust boundary

This checkout does not establish an official signing identity. Never submit secrets through issue reports, scene files or build logs. Report security issues privately to the project maintainers before disclosure. No private signing material belongs in Git.

Local SHA-256 checks identify bytes, not the publisher. Release requires reviewed dependencies and protected CI. Sign Windows binaries and any installer with a trusted publisher and trusted timestamp, verify the expected identity with SignTool `/pa /all /v`. Sign macOS components inside-out, use hardened runtime, Developer ID, notarization and stapling, then verify Gatekeeper on clean hardware. None of these steps is certified here.

For a future protected release job, grant OIDC and attestation write permission only to the trusted post-approval job. Verify with `gh attestation verify <artifact> --repo KaizuneDev/rebot` and review source commit, workflow and runner before install. No such attestation exists for this snapshot. Provenance is not proof of freedom from vulnerabilities. CI in this branch has no publish permissions.
