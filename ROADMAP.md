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
| I1 | 1.0.33 | The services list in the core: groups, services, keys, the predefined list (D-008) | **done** |
| I2 | 1.0.34 | Service types, asked on any port; tools open at the port that answered | **done** |
| I3 | 1.0.35 | Settings > Services: the tree, the edit part, groups, Export and Import | **done** |
| I4 | 1.0.36 | Scan profiles in the core; the 1.0.32 ticks carried over into Default | **done** |
| I5 | 1.0.37 | Settings > Profiles replaces Resources | **done** |
| I6 | 1.0.38 | The Profile dropdown in the main window; a long scan asks first | **done** |
| I7 | 1.0.39 | UI scaling of the new sections and the dropdown, 50% to 200% | **done** |
| J | 1.0.41 | Profiles and Services sections reworked: Load and Save profile, two columns, In profiles (D-009) | **done** |
| K | 1.0.42 | The Profiles list in columns, sorted by a click on a header; Expand all and Collapse all (D-010) | **done** |
| L | 1.0.43 | Profiles list second round: Expand/Collapse in the header, remembered groups, columns always fill, double-click to Services (D-011) | **done** |
| M | 1.0.44 | The Expand/Collapse button shows the double-arrow icon the owner asked for | **done** |
| N | 1.0.45 | The Expand/Collapse button in a header cell of its own, with the dividing line before Name; its icon two plain triangles | **done** |
| O | 1.0.46 | Hide unused in the Profiles list: an eye button in the header hides the services without a tick (D-012) | **done** |
| P | 1.0.47 to 1.0.51 | Profiles, Services in one section (D-013), in five parts: P1 merged section, P2 In profiles: in the service window, P3 several rows, drag and drop, keys, P4 Search in port ranges and the info pane, P5 Enter and Esc in the Settings window | **done** |
| W | 1.1.60 to 1.1.63 | Fingerprints (D-014), in parts: W1 fingerprints in the scan (1.1.60, **done**), W2 Settings > Fingerprints (1.1.61, **done**), W3 fingerprints in services files (1.1.62, **done**), W4 predefined fingerprints (1.1.63, **done**) | **done** |
| X | 1.1.64 | 19 predefined fingerprints, Export and Import fingerprints, dropdowns open below, the Settings spacing standard, the Profile box 200 pixels | **done** |
| Y | 1.1.65 | Default ports for fingerprints; the service window reordered (Group, Name, Service type, Ports), its tab order, square buttons | **done** |
| Z | 1.1.66 | Section 2 of the application requirements in every window but the main one; the name window our own; the Fingerprints grid and info pane; window sizes with the title bar | **done** |
| AA | 1.1.67 | The Profiles, Services columns start at the owner's measured shares | **done** |
| AB | 1.1.68 | No built-in fingerprints: they come from a file or are made by hand; the former built-in ones leave the list once | **done** |
| AE | 1.1.69 | Services, profiles and fingerprints in JSON files beside the program; Import only adds, Restore Defaults per section; All services editable; fingerprints with a service type, rows as found; Import before Export | **done** |
| AF | 1.1.70 | A click on a group only chooses it; Space, Select and Deselect tick all or none, the Windows resources as any group; All services ticks the Windows resources; Restore Defaults asks first, no message; the JSON files in Documents; icons follow the program's theme | **done** |
| AG | 1.1.71 | Import gives a profile that is there the ticks it lacks (deleted services come back ticked) | **done** |
| AH | 1.1.72 | The Windows resources rows act like every row (delete, rename, move, drag, sort, export, import, restore); Import brings in both HTTP and both HTTPS | **done** |
| AI | 1.2.73 | A fingerprint is a service with a conversation: one list, one window ("Fingerprint >>" below the ports), one info pane, one file; no Fingerprints section, no fingerprints.json | **done** |
| AJ | 1.2.74 | "not recognized" after a conversation that does not match; Fingerprint greyed on UDP only | **done** |
| AK | 1.2.75 | The service window in two columns; "Used in these profiles:"; "Fingerprint >>>"; about 800 wide | **done** |
| AL | 1.2.76 | Service window: profiles beside the fields, the conversation below over the full width, the one part that grows; about 600 wide | **done** |
| AM | 1.2.77 | Opens with the conversation when there is one; step rows as high as their buttons, packed at the top | **done** |
| AN | 1.2.78 | The conversation keeps its height; more room goes below it, above OK and Cancel | **done** |
| AO | 1.2.79 | Service window 640 wide; the fields take the extra width; the Fingerprint button 4 lower | **done** |
| AP | 1.2.80 | The "Fingerprint" checkbox shows and switches the conversation, in place of the button; [×] greyed on the last step | **done** |
| AQ | 1.2.81 | [+] makes the service window a row taller and [×] a row shorter, the spare room below the conversation kept | **done** |
| AR | 1.2.82 | Profile > New starts with nothing ticked, no services and no Windows resources (Q97) | **done** |
| AS | 1.2.83 | The conversation scrolls from 9 steps; the Conversation column with the owner's chat icon (Q98) | **done** |
| AT | 1.2.84 | [+] grows a window without spare room by one row, not two | **done** |
| AU | 1.2.85 | The empty "Choose…" step; the conversation's message below the frame, shown while no step is ACCEPT or REJECT | **done** |
| AV | 1.2.86 | Settings > Profiles, Services opens with the profile last shown there | **done** |
| AW | 1.2.87 | `--dark` and `--light` choose the theme of a run; Apply in Settings, in the desktop's order | **done** |
| AX | 1.2.88 | "Profile:" as text; New, Rename and Delete as icon buttons after the dropdown | **done** |
| AY | 1.2.89 | Scan and Scan from file empty the Results list when the scan starts; the favorites and Rescan keep theirs | **done** |
| AZ | 1.2.90 | View > Show unrecognized; the Details pane on a handle, opened by (i) on the tab bar, with Print and Save there; its columns resizable and remembered | **done** |
| BA | 1.2.91 | View > Fit columns: the shown columns fill the list's width, each keeping its share; ticked at the first start | **done** |
| BB | 1.2.92 | The list 12 pixels inside its tab page's frame on all four sides | **done** |
| BC | 1.2.93 | A chosen row under a device is blue across the whole row | **done** |
| BD | 1.2.94 | Scan right after Stop starts at once; the window never waits for the stopped scan | **done** |
| BE | 1.2.95 | No tooltips in the device list | **done** |
| BF | 1.2.96 | View > Show listening (recognized, unrecognized), silent, dead, unknown; sticky Expand/Collapse; Apply greyed without changes; Profile dropdown of 16 rows | **done** |
| BG | 1.2.97 | View > Show alive with Only listening (Only recognized, Only unrecognized) and Only silent; ports asked kept per device; favorites count as known in a Results scan | **done** |
| BH | 1.2.98 | View menu: tick boxes visible again (indentation in the program's own style); the tree never greyed: ticking ticks the items above, unticking unticks those below | **done** |
| BI | 1.2.99 | Only recognized / Only unrecognized also hide a kept device's fingerprint rows of the unticked kind; plain rows and shares stay | **done** |
| BJ | 1.2.100 | The Only ticks side by side under Show alive, each adding its own rows (listening, recognized, unrecognized, silent) | **done** |
| BK | 1.2.101 | Shortcuts: Ctrl+Shift+A, L, R, U, S, D for Show alive and the Only ticks and Show dead; Alt+Shift+U for Show unknown | **done** |
| BL | 1.2.102 | Only listening covers only the rows without a fingerprint (the four Only ticks never overlap); the View ticks filter only the Results list | **done** |
| BM | 1.2.103 | The layered Only ticks: Only recognized and Only unrecognized under Only listening; a level filters once a tick right under it is on | **done** |
| BN | 1.2.104 | One row per port for the services with a conversation: the match, or one "not recognized" row | **done** |
| BO | 1.2.104 | The Windows twin set up: folder, delivery, build.bat, the Inno Setup script (D-017) | **done** |
| BP | 1.2.105 | Chrono IP Scanner on Windows up to the setup: ping, port scan, MAC table, shares, date, shutdown, Tools, updater (D-017) | **done** |
| BQ | 1.2.106 | A self-contained Windows program: no console window, the icon in the program file (D-017) | **done** |
| BR | 1.2.107 | Every frame line at every program scale, on Windows too (pixel ratio 1) | **done** |
| BS | 1.2.108 | Settings > Keyboard shortcuts: every action can have keys, several each; Help > Keyboard shortcuts... (D-018) | **done** |
| BT | 1.3.109 | Every shown text translatable (%1, %n); the US English template (.ts, .pot) and plural file (Part A section 6, missed since S1) | **done** |
| BV | 1.3.110 | Twelve languages (en_GB, es, pt_PT, fr, de, nl, it, nb, sv, fi, da, ja), Qt's own texts in each, the Japanese font when the computer has none; the shortcut page's keys beside their buttons (D-019) | **done** |
