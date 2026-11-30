# Roadmap of Chrono IP Scanner

The first version, built step by step in autonomous mode (the owner's Proceed of 30 November 2026). Every step ends
with its tests and a commit; a finished step is marked **done**. Reviewers come as a separate step when the owner
says; the release script runs at the end, when the owner says.

| Step | Version | What | Status |
|---|---|---|---|
| S1 | 0.0.2 | Skeleton: build, start-up, single instance, `-nograb`, fonts, settings file, translations | **done** |
| S2 | 0.0.3 | UI scaling, theme, Settings window with General (from Chrono Rename) | **done** |
| S3 | - | Look-ups in the reference program and measurements of its windows | **done** |
| S4 | 0.0.4 | Artwork: program icon and every icon, light and dark | **done** |
| S5 | 0.0.5 | Main window: menus, toolbars, range box, Search, tabs, device list, status bar | **done** |
| S6 | 0.0.6 | Ranges, IP and C buttons, alive check, MAC and manufacturer, Scan/Stop/Pause | **done** |
| S7 | 0.0.7 | Names and resources: DNS, NetBIOS, HTTP/HTTPS/FTP, RDP, shares, user, date | **done** |
| S8 | 0.0.8 | Settings sections Performance, Resources, Misc | **done** |
| S9 | 0.0.9 | Right-click menus, Tools, action toolbar, Details pane, filters, rename, comments | **done** |
| S10 | 0.0.10 | Shut down and Abort shut down | **done** |
| S11 | 0.0.11 | Save as, Scan from file, favorites, Print preview, Print | **done** |
| S12 | 0.0.12 | Help: support page, About box, Check for update | **done** |
| S13 | 0.0.13 | The release script: .deb and .rpm into `dist/` | **done** (written; runs when the owner says) |
| B | 0.0.29 | The update as in Chrono Vault: check, download, fingerprint, PackageKit, Restart (D-006) | **done** |
| H | 1.0.32 | Settings > Services and Custom services; every service found shown, opened and saved (D-007) | **done** |
