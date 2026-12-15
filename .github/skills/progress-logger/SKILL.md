---
name: progress-logger
description: Append a structured, factual entry to PROGRESS.md after every meaningful code, firmware, hardware, or documentation change in the Öland repository.
---

# Progress Logging Workflow (`PROGRESS.md`)

After completing any meaningful change to firmware (`FinalProject/`), website (`OlandSite/`), PCB/case files, or documentation (`MTEC 3200/`, `PRD.md`, `README.md`, etc.):

1. Open root `PROGRESS.md`.
2. Insert a new dated section immediately below the `---` divider under **Entry Template** (newest entries first):
   ```markdown
   ## YYYY-MM-DD — Short Descriptive Title
   - **Author / Agent:** Who made the change
   - **Area:** Firmware | OlandSite | Hardware/PCB | Docs/Research
   - **Changes:** Concise bullet list of what actually changed
   - **Files:** Relative paths of key files created or modified
   - **Verification:** Exact commands or physical tests run (never claim tests that were not run)
   ```
3. Keep entries factual and concise—cite real file paths and observed verification results only.
