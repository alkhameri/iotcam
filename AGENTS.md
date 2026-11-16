# Project workflow

## Version control

The owner wants this project tracked in Git with frequent commits and pushes as new work is added. Treat this as an ongoing project preference.

- Read the working tree status before editing. Preserve unrelated work and commit only the changes belonging to the current task.
- Make a commit after each coherent, completed increment: a researched design decision, BOM update, feature, hardware revision, or fix. Do not leave completed work uncommitted at the end of a task.
- Run checks appropriate to the change and review the staged diff before committing. Documentation changes normally need link, arithmetic, and whitespace checks rather than new tests.
- Use clear commit subjects describing the actual change. Do not create empty commits, backdate commits, or split trivial edits merely to increase contribution counts.
- Push completed commits to the configured GitHub remote and tracking branch as part of the task. The owner has authorized this workflow; no repeated permission request is needed for routine commits and pushes.
- Preserve the existing branch workflow. This repository starts on `main`; if later work uses a feature branch, remember that its commits ordinarily count toward GitHub's contribution graph after reaching the default branch.
- Use the repository's configured author identity for `alkhameri`. Verify GitHub associates pushed commits with that account. Do not change global Git identity settings.
- Do not force-push or rewrite published history unless the owner explicitly requests it.
- Verify that the intended local commit is on the remote, then report a short summary and commit/repository link.

## Project records

- Keep `README.md`, `docs/design.md`, `docs/parts-list.md`, and `bom.csv` consistent as requirements and hardware choices change.
- Distinguish proposed designs, vendor specifications, estimates, and measurements from tested implementation.
- Keep credentials, API tokens, Instagram sessions, Wi-Fi passwords, private photos, and generated build files out of Git. Commit documented configuration examples with placeholder values when useful.

## Existing hardware and constraints

- Already owned: nRF7002 DK, an STM32 Nucleo (owner reports C032C6; exact marking to confirm), DE10-Lite FPGA, 64 GB SD card, power bank, wall charger, and prototyping tools.
- The Instagram account must remain personal. Do not silently assume professional-account APIs satisfy the requirement.
- The DE10-Lite is an available development option; its addition has not selected a replacement for the three documented build configurations.
