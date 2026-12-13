# Plugin assignment for an agent

Copy this template into the project assignment and fill in the fields before
implementing. Use [AGENTS.md](../AGENTS.md) as the working contract.

## Objective

- Plugin ID and name: …
- User need and observable behavior: …
- Specific screens, menu, tabs and actions: …
- Resolutions: 800×480 and 1280×480.
- Texts/language and units: …
- Requested out of scope: …

## Data and permissions

- Initial local/demo source: …
- Fields, units, frequency and limits: …
- Validity/expiry and representation of missing data: …
- External access or explicitly authorized diagnostics, if any: …
- Timeout, cancellation and stopping of the data work: …
- What private information must be excluded from logs and delivery: …

## Pinned environment

- Path to the extracted SDK (`CFW_SDK_DIR` to identify it): …
- SHA256 of `sdk.json`, pinned in `sdk.lock.json`: …
- Path to the new project: …
- Host platform/GCC: …
- QNX 6.3 SH4, `QNX_HOST` and `QNX_TARGET`: …

## Instructions to the agent

Read the guides in the order given in `AGENTS.md`. Generate the project with the pinned SDK.
Edit `app.c`, `app.h` and metadata; keep the template's adapter, renderer, transport and
recoverer. Use components from the shared library, without
copying LVGL or private code. Do not block HmiMain/UI; apply data on the
renderer thread. BACK and visibility keep the common navigation. Do not deploy.

## Verifiable criteria

- [ ] Each screen/action of the objective has a verifiable case.
- [ ] Readable preview at both resolutions.
- [ ] Rotation, PUSH, tabs, modal, BACK, releases, zero steps and extremes verified.
- [ ] Missing/expired data visible as invalid.
- [ ] Integrity and lock verified; SH4 build and package correct.
- [ ] If infrastructure changes: focus and process death/recovery rehearsed.
- [ ] Delivery without firmware, PRG, credentials or keys.
- [ ] Report distinguishes host, SH4 and the execution tests actually performed.

## Delivery commands

Replace `SDK` and `PROJECT` with the agreed paths, quoted if they contain
spaces. Keep outputs and errors; do not claim success for commands that were not run.

```text
python SDK/cfw.py new --id demo --name Demo --output PROJECT
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py package --project PROJECT
```

Adapt the ID and name to the objective only in `new`. To iterate on the same project,
repeat check/build/preview/package; do not regenerate over its directory.
Deliver sources, ZIP, receipt, screenshots, commands/results and concrete pending items.
