# Status of Chrono IP Scanner

Version 1.4.128.

The requirements are written (`REQUIREMENTS.md`): Part A, the requirements of every chrono program; Part B, the
requirements of this program, from the reference program. The first version is built (`ROADMAP.md`, S1 to S13) and refined with the owner up to 0.0.26: the owner's sizes,
UI scaling correct at every scale from 50% to 200%, `--reset`, dragging results onto the Favorites tab. The code is on
GitHub from 0.0.26, and the first release with its packages is 0.0.26. From 0.0.29 the program updates itself from
GitHub releases (D-006). From 1.0.32 every service found shows as a row under its device (D-007). From 1.0.39 the
services are one list the person changes (Settings > Services, with service types), and named profiles of ticks
(Settings > Profiles, the Profile box in the main window) choose what a scan asks (D-008). From 1.0.41 profiles are
saved to and loaded from files with their services, and Settings > Services has two columns with the profiles each
service is ticked in (D-009). From 1.0.42 the Profiles list has columns (Name, Ports, Protocol, Service type), sorted
by a click on a header (D-010); from 1.0.43 its groups are remembered open or closed, its columns always fill the
list, and a double-click shows a service in Settings > Services (D-011); from 1.0.44 its Expand/Collapse button shows the double-arrow icon, from 1.0.45 as two plain triangles in a header cell of its own; from 1.0.46 a Hide unused button beside it hides the
services without a tick (D-012).
From 1.0.47 Settings > Profiles and Settings > Services are one section, "Profiles, Services" (D-013, changelist
P, built in parts): the profile's menu and the three dots above the list, New, Edit... and Delete of the services
below it, a service changed in a window of its own, with "In profiles:" from 1.0.48; from 1.0.49 several rows
are chosen at once, moved to a group by dragging or the right-click menu, and Ctrl+N, Ctrl+G, Enter, Delete and Space
work in the list; from 1.0.50 Search finds a number inside
port ranges, and an info pane opened with (i) shows the chosen service and the profiles that tick it. From
1.0.51 Enter never presses OK in the Settings window, and Esc asks first when something was changed. From 1.0.53
the section lines up with the sidebar and the buttons, and a closed info pane opens from a tab right of the list.
From 1.0.57 the Results and Favorites lists have the same Expand/Collapse button in their header's corner, and the
status icon stands centred under the word Status. From 1.0.58 the Settings window has a margin of 12 pixels on all
four sides (scaled), and the closed pane's strip of Profiles, Services stands in that margin. From 1.0.59 the frames
of lists and text boxes have all four lines at every scale (from 1.2.107 the tab pane too, on a screen of pixel ratio 1), and the columns of Profiles, Services keep their shares
of the list at every window size; a dragged edge is remembered.
From 1.1.60 a service can be recognized by a fingerprint, a conversation with the port (SEND, GET, ACCEPT, REJECT,
AND, OR, WAIT) that must succeed to the end (D-014); a recognized port shows that service instead of HTTP or HTTPS.
From 1.1.61 Settings > Fingerprints lists them, with New..., Edit... (a window with the conversation, one step per
line) and Delete, and the service window's Service type offers them. From 1.1.62 services and profile files (format
3) carry the fingerprints their services use. From 1.1.63 fingerprints for Cockpit, Grafana, Home Assistant,
Jellyfin, Nextcloud, Node-RED and Proxmox VE come with the program.
From 1.1.64 19 fingerprints come with the program (Nextcloud and ownCloud, Jellyfin and Emby told apart), the
Fingerprints section exports and imports them, every dropdown opens below its box, and the Settings window follows
the spacing standard (18 pixels beside the sidebar, 24 above the buttons, Restore Defaults at the left).
From 1.1.65 every fingerprint has default ports, which fill a new service's ports when it takes that type; the
service window reads Group, Name, Service type, Ports, with Tab in that order and small square [+] and [×] buttons.
From 1.1.66 every window but the main one follows section 2 of the application requirements (12 pixels around, 24
above the buttons, 6 between; windows keep their size and place, dialog boxes are fixed and centred); the name
window is our own; Settings > Fingerprints is a grid (Name, Ports, Protocol, Steps) with an info pane.
From 1.1.68 the program comes with no fingerprints (the owner): they come from a file (Import fingerprints...) or
are made by hand; the ones 1.1.60 to 1.1.67 came with leave the list once, unless changed or used by a service.
From 1.1.69 the predefined services, profiles and 20 fingerprints are in two JSON files beside the program
(`data/services.json`, `data/fingerprints.json`, D-015), read at the first start and by Restore Defaults; Import
only adds; All services is a profile like the others; a fingerprint has a service type and its row reads "SMTP (25)
Exim", shown as soon as the port is open; nothing of older versions is read.
From 1.1.70 a click on a group in Profiles, Services only chooses it; Space and the right-click menu's Select and
Deselect tick all or none of the chosen rows, the Windows resources as any group; All services ticks the Windows
resources; Restore Defaults asks first; the first start copies the two JSON files to Documents/chrono-ip-scanner,
where Import opens; the icons follow the program's light or dark theme (Breeze, Breeze Dark), so every icon is
visible in both. From 1.1.71 Import gives a profile that is already there the ticks it lacks, so deleted
services come back ticked. From 1.1.72 the Windows resources rows act like every other row: deleted (Ctrl+A
and Delete empty the list), renamed, moved, dragged, sorted, exported, imported and restored; they are kept in the
list and in data/services.json; Import brings in both HTTP and both HTTPS of the file.
From 1.2.73 a fingerprint is a service with a conversation (D-016): one list, one service window (the conversation
behind "Fingerprint >>" below the ports), one info pane and one file, data/services.json; the Fingerprints section and
data/fingerprints.json are gone, and a recognized row reads "SMTP (25) Exim" with the service's own name.
From 1.2.74 a conversation that does not match leaves "HTTPS (8096) Emby, not recognized" (grey in the list), and a
service with only UDP ports has its Fingerprint button greyed: "A conversation requires TCP".
From 1.2.75 the service window has two columns: the fields and the conversation left, "Used in these profiles:"
right; "Fingerprint >>>"; about 800 wide.
From 1.2.76 (the owner's mockup) the profiles stand beside the fields, the conversation below over the full width is
the one part that grows in height, and the window is about 600 wide.
From 1.2.77 a service with a conversation opens with it showing; its step rows are as high as their buttons.
From 1.2.78 the conversation keeps its content's height; a taller window gives the room below it.
From 1.2.79 the window opens 640 wide; more width goes to the fields, the profiles keep theirs.
From 1.2.80 a "Fingerprint" checkbox shows and switches on a service's conversation; off keeps the steps.
From 1.2.81 [+] and [×] make the service window a row taller or shorter.
From 1.2.82 Profile > New starts with nothing ticked.
From 1.2.83 the conversation scrolls from 9 steps, and the services list has a Conversation column.
From 1.2.84 [+] grows the service window by exactly one row also when it has no spare room.
From 1.2.85 a conversation starts with an empty "Choose…" step, and its message stands below the frame.
From 1.2.86 Settings > Profiles, Services opens with the profile last shown there.
From 1.2.87 `--dark` and `--light` choose the theme of a run, and Settings has Apply beside OK and Cancel.
From 1.2.88 the profile's New, Rename and Delete are icon buttons after the Profile dropdown.
From 1.2.89 Scan and Scan from file empty the Results list when the scan starts.
From 1.2.90 View > Show unrecognized hides the service rows that were not recognized (and a device with nothing
else), and the Details pane opens from an (i) on the tab bar, on a handle with a closed strip, as in Profiles,
Services; its Print and Save stand on the tab bar, and its columns can be dragged and are remembered.
From 1.2.91 View > Fit columns (ticked at the first start) makes the list's columns fill its width.
From 1.2.92 the list stands 12 pixels inside its tab page's frame on every side.
From 1.2.93 a chosen row under a device is blue across the whole row.
From 1.2.94 Scan right after Stop starts at once.
From 1.2.95 the device list shows no tooltips.
From 1.2.96 View > Show alive and the row-level Show unrecognized are replaced by Show listening (with Show recognized
and Show unrecognized one step in, narrowing it), Show silent, Show dead and Show unknown; the list's Expand/Collapse
button is a sticky toggle, remembered per list; Apply in Settings is greyed while no change is pending; the Profile
dropdown shows up to 16 rows.
From 1.2.97 View > Show alive is back on top, narrowed by Only listening (with Only recognized and Only unrecognized
under it) and Only silent; silent means the ports were asked and none answered, so a Quick result shows under Show
alive alone; each device keeps whether its ports were asked, also in saved lists and the favorites; a favorite that
does not answer a Results scan is dead, not unknown.
From 1.2.98 the View menu's tick boxes show again on a dark desktop, and nothing in the View tree is greyed: ticking an
item ticks the items above it, unticking one unticks the items below it.
From 1.2.99 Only recognized and Only unrecognized also hide a kept device's fingerprint rows of the unticked kind; its
plain rows and shared folders stay.
From 1.2.100 the four Only ticks stand side by side under Show alive, each adding its own: Only listening every row of
an open port, Only recognized and Only unrecognized the fingerprint rows that did or did not match, Only silent the
devices whose ports were asked and none answered.
From 1.2.101 they have shortcuts: Ctrl+Shift+A (Show alive), L, R, U, S, D (the Only ticks, Show dead) and Alt+Shift+U
(Show unknown).
From 1.2.102 Only listening covers only the open ports without a fingerprint, so no row is of two kinds; the View
ticks filter only the Results list, and the Favorites list always shows every favorite.
From 1.2.103 the Only ticks are layered: Only recognized and Only unrecognized two steps in under Only listening; a
level filters only once a tick right under it is on, so Only listening alone shows every open port and a fingerprint
tick shows only its own kind.
From 5 December 2026 a Windows version is under way (D-017): the Windows twin builds the setup with every build.
From 1.2.105 the program builds on Windows, and its setup is made there: ping, the port scan, the MAC table, the
shares, the date, remote shutdown, the Tools menu and the updater have Windows counterparts. From 1.2.106 it is a
window program on Windows, never a console one, with its icon in the program file.
From 1.2.104 the services with a conversation on one port make one row: the ones that matched, or one "HTTPS (443),
not recognized" row.
The application requirements in Part A are the finished version of 30 November 2026; the Help menu and the About box
follow them (D-005).
From 1.1.67 the columns of Profiles, Services start at the shares the owner measured in his own list.

From 1.2.108 every action of the program can have keys, several each, in Settings > Keyboard shortcuts (also opened
by Help > Keyboard shortcuts...), as in Chrono Viewer and Chrono Vault: the rows under the headings of the menus, the
toolbar and the right-click menu; a key in use is asked before it moves (D-018).

From 1.3.109 every text a person sees is translatable, and the US English template is in translations/
(chrono-ip-scanner.ts and chrono-ip-scanner.pot, 435 texts) with the US English plural file; other languages can now
be added with Poedit (Part A section 6).

From 1.3.110 the program comes in 13 languages (Settings > General > Language, each named in its own language):
US and UK English, Spanish, Portuguese (Portugal), French, German, Dutch, Italian, Norwegian Bokmål, Swedish, Finnish,
Danish and Japanese, Qt's own texts included; a computer without a Japanese font uses the Noto Sans JP that comes
with the program (D-019). On the Keyboard shortcuts page the keys stand right beside their buttons.

From 1.3.111 a language chosen in Settings > General shows at once in every window, as the theme and the scaling do;
the devices found, a running scan and what is chosen stay. OK and Apply keep it, Cancel puts back the language
shown before. From 1.3.112 the dropdowns of General and Misc widen for a language's longer words.
From 1.3.113 the Settings sidebar is General, Performance, Profiles Services, Keyboard shortcuts and Apps: Misc is
gone (the programs are in Apps, the alternate rows and Delete stored data in General, the NetBIOS charset in
Performance), and the Language list has the language in use at the top.
From 1.3.114 Settings > Apps holds app links (D-020): as many as the person wants, each a card, opening the services
it ticks with a program and its options (values such as {ip} and {port}), or with the desktop's own program for HTTP,
HTTPS and FTP; every service has one default, which a double-click opens, also chosen in the service's window
("Application:"). Delete stored data stands under the heading "Factory reset".
From 1.3.116 a card's ⋮ stands on a circle, as above Profiles, Services, and a double-click on a card opens its Edit
window.
From 1.3.117 the packages are named with hyphens, from 1.3.118 without the system (chrono-ip-scanner-<version>-x86_64.deb
and .rpm, chrono-ip-scanner-<version>-x64-setup.exe, D-021), and a Windows install finds its updates.
From 1.3.121 the packages have the masters' names: chrono-ip-scanner-<version>-amd64.deb, -x86_64.rpm and -setup.exe.
From 1.3.122 a tick in Settings > Profiles, Services turns Apply on, and ticking it back turns Apply off.
From 1.3.119 the names of all services under a device start at the same position, with or without an icon.
From 1.3.120 a conversation can POST and SHOW a value of the reply after the service's name (D-022), and VMware ESXi
is recognized with its version: "HTTPS (443) VMware ESXi 6.7.0 build-15160138".
