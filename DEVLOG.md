# Development log of Chrono IP Scanner

Append-only: one entry per finished task.

## 30 November 2026: requirements written

`REQUIREMENTS.md` written: Part A copies the shared application requirements (with scaling down spelled out), Part B
describes this program from 40 captures of the reference program. Decisions D-001 to D-004 recorded.

## 30 November 2026: requirements brought in line with the finished application requirements

Part A copied again (sections 8 Fonts, 9 License, 10 About box added). Part B: Help holds "Open the support page"
and "About..." (F1), the About box is a window with the repository link, licence text and Check for update. D-005
recorded.

## 30 November 2026: S1, the skeleton (0.0.2)

Build in core, windows and program; `-nograb` (L-9), single instance with the activation token, the Noto fonts, the
settings file, the Poedit translation build, a main window that keeps its size and place. Tests: test_version,
test_program_start.

## 30 November 2026: S2, scaling, theme and Settings window (0.0.3)

Chrono Rename's settings, scaling, theme, fixed places and icon code taken over and adapted (namespace, title, no
carry-over of old settings); the Settings window also keeps its place. Settings > Options... opens it. Tests:
test_settings_window (range, OK, Cancel, grows and shrinks, the main window keeps its size, its place kept).

## 30 November 2026: S3 measurements, S4 artwork (0.0.4)

S3: the main window measured from the captures (private). The action toolbar, the Details pane and a share's
Properties were asked of the twin machine. S4: the program icon and 24 icons in light and dark, all our own;
test_artwork.

## 30 November 2026: S5, the main window (0.0.5)

Menus and toolbars as the reference program's, the range box with its example, Search, the Results and Favorites
tabs, the device list with its column menu and number sort, the status bar; every part at the measured place.
Tests: test_main_window; test_program_start updated to the reference first size.

## 30 November 2026: S6, ranges and the alive check (0.0.6)

Range parsing, the IP and C buttons, the alive check (unprivileged ICMP, TCP knock at high accuracy, the ARP table),
MAC address and manufacturer, Scan/Stop/Pause with the percentage, dead and unknown devices, the ranges kept.
Tests: test_scan_parts, test_scan (a real ping of 127.0.0.1).

## 30 November 2026: S7, names and resources (0.0.7)

DNS and NetBIOS names, the NetBIOS group and user, HTTP/HTTPS/FTP banners, RDP, shared folders and printers, the
date; shown under each device. The private scan skips private words in the IEEE company list (the owner, Q20).
Tests: test_resources, test_main_window (rows under a device).

## 30 November 2026: S8, the Settings sections (0.0.8)

Performance, Resources and Misc with the reference program's options and defaults; the scan reads them; NetBIOS
names in the chosen charset; alternate rows; Delete stored data asks first. Tests: test_settings_window,
test_resources.

## 30 November 2026: S9, the device commands (0.0.9)

The right-click menus as the reference program's, Tools on Linux, Copy, Rescan, Add to favorites and Delete,
Rename and Edit comment in the list and kept per device, the action toolbar, the Details pane, the share Properties
dialog box. Tests: test_device_actions.

## 30 November 2026: S10, Shut down (0.0.10)

The Shutdown options dialog box as the reference program's, Shut down and Abort shut down through Samba's net rpc,
each failure said with the computer's answer. Tests: test_shutdown.

## 30 November 2026: S11, files and printing (0.0.11)

Save as HTML, XML and CSV, Scan from file, the favorites kept between starts and Load favorites, Print preview and
Print. Tests: test_device_export, test_files.

## 30 November 2026: S12, Help and the About box (0.0.12)

Open the support page; the About box on F1 as a window with the licence text, kept size and place; Check for
update against GitHub's latest release. Tests: test_about.

## 30 November 2026: S13, the release script (0.0.13)

`build-release.sh` and `packaging/` adapted from Chrono Rename: no media libraries, Qt's TLS and print plugins, the
network tools as dependencies, the start menu entry. Written and checked (syntax, a test install that starts), not
run: it runs at the end, when the owner says.

## 30 November 2026: toolbar buttons with a permanent frame (0.0.17)

Every toolbar button keeps its button frame, not only under the mouse (the owner, Q25). Test: test_main_window.

## 30 November 2026: the version in the window title (0.0.18)

The main window's title reads "Chrono IP Scanner" and the version (the owner). The release script shows the
package manager's last messages when a package does not install in a test container (the owner, Q26). Test:
test_program_start.

## 30 November 2026: lower toolbar buttons, Scan centred (0.0.19)

The toolbar buttons 24 pixels lower at desktop text of 11 points (31 reference pixels instead of 47), and the Scan
button's icon and word together in its middle, as in the owner's mockup. Test: test_main_window.

## 30 November 2026: a narrower Scan button, lower rows, larger row icons (0.0.20)

The Scan button 26 pixels narrower (64 reference pixels instead of 90), the result rows the owner's own 24 pixels
high at 100% (they were 32 on his screen), and the row icons in a box of 21 pixels instead of 16, so the drawn
monitor stands about as high as the reference program's icon (the owner). Test: test_main_window.

## 30 November 2026: the owner's first-start size and columns, and --reset (0.0.21)

The main window starts at 1092 by 697 and the columns at 70, 165, 120, 325, 150 and 200 (Status, Name, IP,
Manufacturer, MAC address, Comments), the owner's pixels at 100%, in the Results and the Favorites tab alike. The
option `--reset` starts the program as if freshly installed: everything stored is removed before anything reads it.
Tests: test_main_window, test_program_start.

## 30 November 2026: windows open centred on the main window the first time (0.0.22)

The Settings window, the About box and the print preview open centred on the main window the first time, or on the
desktop when it is not visible; after that at their stored size and place (the owner). The dialog boxes share the
same centring, now by the window's outer size, title bar included. Test: test_main_window.

## 30 November 2026: tabs and the Scan word scale correctly; own OK and Cancel icons (0.0.23)

The tab bar was scaled twice (half its size at 50%, double at 200%); it is now scaled once. The word beside the Scan
icon was shortened at every UI scaling but 100%; the icon and word are now centred at their real size. OK and Cancel
carry our own icons in the program's theme, since the desktop's could not be seen on a light window. Measured at
every scale from 50% to 200%. Test: test_main_window.

## 30 November 2026: results dragged onto the Favorites tab (0.0.24)

As in the reference program, the selected devices on the Results tab can be dragged onto the Favorites tab itself;
the drop does what Add to favorites does: the devices are copied, none twice, and the Results tab stays shown.
Anywhere else the pointer shows that they cannot be dropped. Test: test_main_window.

## 30 November 2026: the dragged rows 30% opaque (0.0.25)

While results are dragged onto the Favorites tab, the selected rows are drawn 30% opaque, as in the reference
program, so the place to drop shows through; rows between them that are not selected are left out. Test:
test_main_window.

## 30 November 2026: square toolbar buttons (0.0.26)

Every toolbar button but Scan is square, 31 by 31 reference pixels instead of 29 wide (the owner). Test:
test_main_window.

## 30 November 2026: the range box has the focus at the start (0.0.27)

At the start the IP address range box has the keyboard focus, not the Search field, so the range can be typed at
once (the owner). Test: test_main_window.

## 30 November 2026: our own Yes, No and Close icons (0.0.28)

Yes, No and Close carry our own icons in the program's theme, as OK and Cancel do since 0.0.23: the desktop's were
white and could not be seen on a light window. Test: test_main_window.

## 30 November 2026: the update, as in Chrono Vault (0.0.29)

The program updates itself from GitHub (Part A section 11, D-006): an automatic check as Settings > General says
(Daily, Weekly, Monthly, Never; default Daily) and the About box's Check for update; the newest release with this
install's package is offered in an "Update available" box, downloaded to Downloads with progress and Stop, checked
against GitHub's SHA-256 fingerprint, installed through PackageKit, then Restart. Reviewers: round 1 found a skipped
version bringing back an older one, Cancel during a download, a rate limit or a sign-in page shown as "no internet",
and Check for update doing nothing during an automatic check (all fixed); round 2 nothing real. Tests:
test_release_check, test_update, test_about, test_settings_window.

## 30 November 2026: Close after the install closes only the box (0.0.30)

After the update is installed, Restart closes the program and starts the new version; Close closes only the box,
and the program goes on (the owner, Q31; D-006 item 3). Test: test_update.

## 30 November 2026: version raised to test the update (0.0.31)

Only the version number goes up, so the owner can test the update from 0.0.30 to 0.0.31. Test: test_version.

## 30 November 2026: the Services and Custom services sections (1.0.32)

Changelist H (D-007; the owner's decisions Q35 to Q37; the owner set the version to 1.0.32). Settings has six
sections: Resources keeps the Windows items; Services is a tree of nine groups with 37 services, a tick per group
(all, none, "–") and a Search field; Custom services edits the person's own services in place (On, Name, Group,
lines of ports `22, 25, 8876-8889` with TCP, UDP or TCP+UDP, [+], [×], Add a service, the reason in red, Sort by,
Export... and Import... as JSON). HTTP, HTTPS, FTP and RDP moved from Resources with the ticks people had. The scan
asks every alive device for the chosen services (new `service_probe`: TCP connections and greetings, web server
names, DNS, NTP, SNMP, mDNS and UPnP questions on UDP, as many ports at once as the open-files limit allows, up to
512 per device). Every service found shows as "SMTP (25), ESMTP Postfix" in the list, the Details pane, printing,
HTML, XML and CSV; HTTP, HTTPS, FTP, SSH, Telnet and RDP rows open as Tools does; every service row has Copy address.
Favorites files of earlier versions still load. UI scaling of both sections measured at all 31 scales from 50% to
200% in both themes (private `scratchpad/measure_service_sections.cpp`): no problems on a Full HD screen. Reviewers:
round 1 found a full custom range (`1-65535`) taking about 25 minutes per filtered device (now about 3, with 512
ports at once instead of 64); round 2 nothing real. Tests: test_services, test_service_settings, test_device_export,
test_device_actions, test_settings_window, test_main_window, test_files, test_scan.

## 1 December 2026: services, service types and profiles (1.0.33 to 1.0.40)

Changelist I (D-008), built in autonomous mode, one commit per subtask. Settings has General, Performance, Profiles,
Services, Misc. Services is one list the person changes entirely: groups like folders and services outside them, a
tree with an edit part (Name, Group, port lines with TCP / UDP / TCP+UDP, Service type), New / Save / Delete, an
unsaved change asking Discard / Save / Cancel, groups added, renamed and deleted in the tree, Export and Import of
services, groups and profiles (1.0.32 files read too). The service type decides how a service is asked on any port
(SMTP on 10025 still reads the greeting) and opens HTTP, HTTPS, FTP, SSH, Telnet and RDP at the port that answered.
Profiles are named sets of ticks (Windows resources and services): Default, All services, and suggestions; the ticks
of 1.0.32 carried over into Default. A Profile dropdown in the main window picks the profile; a scan estimated
above five minutes asks first. UI scaling measured at all 31 scales, both themes (the chosen row now scrolled into
view, no empty message line). Reviewers: round 1 nothing real. Tests: test_service_list, test_scan_profiles,
test_services, test_service_settings, test_profile_settings, test_settings_window, test_scan, test_main_window.

## 1 December 2026: the Profiles and Services sections reworked (1.0.41)

Changelist J (D-009). The main window got the label "Profile:" and a dropdown as narrow as the owner drew it; All
services is listed last. The tick boxes of Settings > Profiles were invisible on the owner's desktop: KDE reports a
dark colour scheme and refuses the program's own, and Qt's Fusion style picks its box outline by that scheme, so a
light program got outlines that cannot be seen on white (found by drawing the section on the real desktop with and
without the KDE theme); the program now outlines the boxes itself there too. A "–" group goes round three steps;
Load profile and Save profile carry the services along; Services has two columns with "In profiles:"; every
section starts and ends on the lines of the list of sections. Measured at 31 scales in both themes. Tests:
test_scan_profiles, test_profile_settings, test_service_settings, test_scan, test_service_list, test_services,
test_settings_window. Reviewers: round 1 nothing real; the file name proposed for a profile with "/" in its name now uses "-".

## 1 December 2026: the Profiles list in columns (1.0.42)

Changelist K (D-010). The list of Settings > Profiles has the columns Name, Ports, Protocol and Service type under
headers, with the groups as full-width bold rows on a grey band, like the date groups of a mail program. A click on
a header sorts the services inside each group; the groups keep their order. The columns fit the list's width until
the person drags one; a cut-off value shows whole in a tooltip. Search looks in every column. Two icon buttons,
Expand all and Collapse all, stand left of the Search field. Pictures at 100% and 200% in both themes. Tests:
test_profile_settings, test_scan_profiles. Reviewers: four rounds. Fixed on their findings: the grey band now
follows a theme switch, the list is sorted once after it is built, the columns fit again when the list is shown,
the Windows resources keep their order, equal values stay A to Z both ways. Round 4 found nothing real.

## 1 December 2026: the Profiles list, second round (1.0.43)

Changelist L (D-011). One Expand/Collapse button in the header's corner with the owner's icon (a dark version made from
it); the Search field ends where the dropdown ends, Load and Save profile span New to Delete at equal width; a
click chooses the whole row; the groups open as the person left them, kept in the settings file; the columns always
fill the list (a drag takes from the columns to the right, a resize keeps the shares); a double-click on a service
shows it in Settings > Services. Pictures at 100% and 200% in both themes. Tests: test_profile_settings,
test_service_settings, test_settings_window, test_artwork, test_scan_profiles.

## 1 December 2026: the double-arrow Expand/Collapse icon (1.0.44)

The Expand/Collapse button in the header of the Profiles list showed the tree icon with plus and minus
(expand-collapse-all.svg); the owner had asked for the double-arrow icon (Q69). It now shows
art/icons-*/expand-collapse.svg. Tests: test_artwork, test_profile_settings.

## 1 December 2026: the Expand/Collapse button in a cell of its own (1.0.45)

The header painted the Name section across the button, so the dividing line between the button and Name that
the owner's mockup shows was missing. The button's area is now painted as a header cell of its own. The
owner asked for triangles, not arrows: the stems are gone from art/icons-*/expand-collapse.svg. Tests:
test_profile_settings, test_artwork.

## 1 December 2026: Hide unused in the Profiles list (1.0.46)

A second button in the Profiles list's header, right of Expand/Collapse, in a cell of its own with the owner's eye
icon (D-012). Pushed in, its cell is drawn pressed in and the services and Windows resources without a tick are
hidden, with the groups left empty; a tick taken off keeps its row until the list is shown again. Kept in the
settings file. REQUIREMENTS.md B10.3.1 item 5 now names the double-arrow icon. Tests: test_profile_settings,
test_artwork.

## 2 December 2026: Profiles, Services, part 1 (1.0.47)

Changelist P (D-013), built in autonomous mode. Settings > Profiles and Settings > Services became one section,
"Profiles, Services": a "Profile:" button with New..., Rename... and Delete in front of a short dropdown, three dots
in the upper right corner (Save and Load profile, Export and Import services, Restore predefined services), and
below the list New (Service..., Group..., Predefined group), Edit... and Delete, then Search. A service opens in a
window of its own (New, Edit..., a double-click), its OK greyed until the service is right. A group that holds
services is not deleted. What Settings > Services did lives in service_actions.cpp; section_services is gone.
Tests: test_service_settings (rewritten), test_profile_settings, test_settings_window, test_main_window,
test_scan_profiles.

## 2 December 2026: Profiles, Services, part 2 (1.0.48)

The service window got "In profiles:", every profile with a tick (All services ticked and greyed, a new service in
none); OK keeps the ticks with the service, and the list shows them at once. An empty Ports field no longer shows
the red "Type one or more ports..." line: OK stays greyed until ports are typed; a wrong port still says what is
wrong. Tests: test_service_settings, test_profile_settings, test_settings_window.

## 2 December 2026: Profiles, Services, part 3 (1.0.49)

Several rows are chosen at once (Ctrl and Shift, mouse and keyboard). Edit... is greyed then; Delete asks once for
all the chosen services; Export services... writes only them, with their groups and without profiles, when more
than one is chosen. Chosen services are dragged onto a group (the dragged picture 30% opaque, in service_drag.cpp)
or moved with the right-click menu's "Move to group", which also has New, Edit and Delete. Keys: Ctrl+N, Ctrl+Shift+N
and Ctrl+G, Enter, Delete and Space. Tests: test_service_settings, test_profile_settings, test_settings_window.

## 2 December 2026: Profiles, Services, part 4 (1.0.50)

Search finds a typed number inside port ranges ("8880" finds 8876-8889). An (i) button opens an info pane right of
the list, on a splitter that closes it when dragged past its least width; closed the first time, then open or closed
and as wide as it was left. It shows, never changes: a service's name, group, port lines, type with one line on what
it does, and the profiles that tick it as links that show that profile; a group's count of services and ticks; how
many rows are chosen; or "Choose a service to see its details." Tests: test_service_settings, test_profile_settings,
test_settings_window.

## 2 December 2026: Profiles, Services, part 5 (1.0.51)

Enter no longer presses OK anywhere in the Settings window, and no button is drawn as the one Enter presses (the
button box made OK the default as it was shown: taken back in the window's show event). Enter on a button that has
the focus presses it, as Space does. Esc closes the window at once when nothing was changed, and asks "Discard your
changes?" when something was: every section's fields are remembered after loading and compared; Profiles,
Services compares its services and profiles with those stored. Pictures at 100% and 200%, both themes, with the
info pane open. Tests: test_settings_window, test_service_settings, test_profile_settings, test_main_window,
test_scan_profiles.

## 2 December 2026: requirement items in comments (1.0.52)

The push scan read requirement items written with four numbers joined by dots in four code comments as a private
word (they look like a network address) and refused the push. They are written "B10.3.1, item 10" now; the scan is
unchanged.

## 2 December 2026: layout of Profiles, Services (1.0.53)

Changelist Q. The top row was taller than its buttons (the large three dots) and stood below the sidebar's top: the
dots are now as wide as the list's scroll bar and as tall as the dropdown. The room above Restore Defaults, OK and
Cancel moved out of the section into the window, so the sidebar ends on the New row; the buttons end where the Search
field ends, with as much room below them. Closed, the pane is hidden with its handle, so the list runs to the Search
field's edge; a strip right of the list opens it by dragging, a tab with a small triangle by a click
(pane_splitter.cpp). Open, the handle is 8 pixels to the mouse and drawn as a grey band with dots. The three dots'
menu opens to the left, inside the window. Tests: test_service_settings, test_settings_window, test_profile_settings.

## 2 December 2026: the three dots and the pane handle (1.0.54)

The three-dot button is as large as (i) beside it, square. It is Qt's own menu button again: opening the menu by a
click of my own left the button looking hovered after the menu closed (the button never heard the mouse leave while
the menu held it); the menu now moves itself as it appears, its right edge on the button's, inside the window. The
open pane's handle shows only five dots, no grey band; it stays 8 pixels wide to the mouse. Tests:
test_service_settings, test_profile_settings, test_settings_window.

## 2 December 2026: round hover for (i) and the three dots (1.0.55)

Changelist R. (i) and the three dots are round buttons (round_button.cpp): nothing until the mouse is on them, then
a round backdrop a shade darker than the background (lighter in the dark theme), deeper while pressed, with the
"i" and the dots in its middle; while the info pane is open, an outline of a circle round the (i). The style sheet on
the three dots is gone. Tests: test_service_settings, test_profile_settings, test_settings_window.

## 2 December 2026: round buttons 28 pixels, dots centred (1.0.56)

Changelist S. (i) and the three dots are 28 pixels at 100% (scaled), never taller than the dropdown. The dots were
centred on the letter's box, which stands off the dots of "⋮"; they are now centred on what is seen. Tests:
test_service_settings.

## 2 December 2026: README brought up to date (1.0.56, documents only)

The six README pictures retaken from the current program, with the same made-up devices: the Profile dropdown, the
service rows with their ports, Settings with its four sections. The texts: the Profile box in "What it does", the
services any profile asks, Settings > Profiles, Services as one section, the install example at 1.0.56. No code
changed, no tests, no reviewers.

## 2 December 2026: README picture of Settings > Profiles, Services (1.0.56, documents only)

The owner's yes to Q96: a seventh README picture, `images/readme/profiles-services-dark.png`, the section in the dark
theme at 1000 by 700 with HTTP chosen and the details pane open, below the Settings > General picture.

## 2 December 2026: Expand/Collapse in the device lists' header (1.0.57)

Changelist T. The Expand/Collapse button of Settings > Profiles, Services is now a shared header class
(`src/ui/expand_collapse_header`), used by that section and by the Results and Favorites lists (B6, item 10): in the
header's corner above the fold arrows, it opens every device row shown when one is closed, else closes them; greyed
while no device shown has an arrow. The Status column is widened once by the cell; at the owner's wish the status
icon is drawn centred under the word Status (measured within half a pixel at 100% and 200%). The version was raised
only after the owner tested a build still called 1.0.56: a build handed out for testing carries its new version at
once. Tests: test_main_window (two new), test_service_settings, test_profile_settings. Reviewers: one round, nothing
real (two findings checked and found wrong: the icon is centred, and the widths and their mark are saved together).

## 2 December 2026: Settings margins the same on all sides (1.0.58)

Changelist U, from the owner's mockup. The Settings window had 22 pixels on the right and at the bottom (the
window's margin plus the section page's and the button row's own); now 12 pixels at 100% on all four sides, scaled
(Part A section 5, item 3). The section pages and the button row have no margin of their own, so the sections (with
their scroll bar) and the buttons end on one column. The closed pane's strip of Profiles, Services moved from the
section into the window's margin: right of the page, following the list when shown, hidden, resized or scrolled.
Measured at 100%: 12 on every side in both themes; at 200%: 24, the list's and Search box's frame line drawn one pixel
inside its widget (25), as before. The README's two Settings pictures retaken. Tests: test_settings_window (one new),
test_service_settings, test_profile_settings. Reviewers: three rounds; round 1 found the scroll bar against the
window's edge (the margin was first kept inside the section), round 2 the strip over the page's scroll bar; both
fixed; round 3 nothing real.

## 2 December 2026: Frames at every scale, column shares kept (1.0.59)

Changelist V, from two screenshots of the owner. First: above 100% the right and bottom frame lines of the
Profiles, Services list and the Search box were missing. Measured: missing at 105% and 150%, one pixel inside at
200%. Cause: the style answered where a frame's contents go (SE_ShapedFrameContents) at 100% and enlarged the answer,
and the rounding gave a frame of -1 pixel on the right and below, so every page and list stood a pixel outside its
parent and was cut off; the frames themselves were also drawn at 100% into an enlarged painter. Both are now done at
the real size (`scaled_style.cpp`); measured afterwards: the line on the last pixel at 100%, 105%, 150% and 200% in
both themes. Second: after maximize and restore the columns lost their relative widths. Cause: the shares were taken
again from the pixel widths at every resize, so a list narrower than Qt's least column widths changed them for good.
Now each column keeps a share (together 100%), set only by the first fit and by a drag of an edge; a drag's shares are
stored (`profiles/column-shares`, removed by Delete stored data). REQUIREMENTS.md B10.3.1, item 3 updated. Tests:
test_settings_window (one new: frame lines at 105% and 150%; 200% does not fit the test's small screen),
test_profile_settings (one new: shares through a narrow window, a drag remembered), test_main_window. Reviewers: one
round, nothing real.

## 2 December 2026: Fingerprints in the scan (1.1.60)

Changelist W, part 1 (D-014; the owner raised the version to 1.1). A fingerprint is a conversation with a port:
SEND, GET, ACCEPT, REJECT, AND, OR and WAIT; the ACCEPT and REJECT lines after a reply form its inspection block, with
AND/OR groups and SEND or GET starting the next block as AND (REQUIREMENTS.md B10.6). A service whose Service type is
a fingerprint is found only when its conversation succeeds on a TCP port that answered; the port is talked to
encrypted when it answers that way, else plain. A recognized port stands in for its HTTP or HTTPS row; it is a web row
only when the conversation used GET. Fingerprints are kept with the services, with the predefined ones the person
deleted. New: `src/core/fingerprint`, `src/core/conversation`, test_fingerprint (a scripted test server, and
openssl's own server for the encrypted case). Reviewers: three rounds; round 1 found a greeting counted as the answer
to the first SEND (now set aside), round 2 a non-web fingerprint shown as a web row (now a plain row); round 3
nothing real.

## 2 December 2026: Settings > Fingerprints (1.1.61)

Changelist W, part 2. A section of its own between Profiles, Services and Misc: the fingerprints by name, New...,
Edit... and Delete, and "Restore predefined fingerprints..." in the three dots (Restore Defaults does the same). The
fingerprint window holds the name and the conversation, one step per line with its command, its text (a 1 to 60
seconds box for WAIT) and up, down, add and remove; the checks of an AND or OR group stand indented; OK says why it
refuses. The service window's Service type lists the fingerprints after the types; the services list and the info
pane show the fingerprint's name. A fingerprint in use is not deleted; Restore predefined services keeps the
fingerprints; Delete stored data names them. A predefined fingerprint whose name is taken comes back as "Name
(predefined)". Tests: test_fingerprint_settings (new), test_fingerprint, test_settings_window, test_service_settings,
test_profile_settings. Reviewers: four rounds; found and fixed: the Delete stored data question not naming
fingerprints, step rows deleted during their own click, a duplicate name on restore, a WAIT's number kept as text;
round 4 nothing real.

## 2 December 2026: Fingerprints in services files (1.1.62)

Changelist W, part 3. Export services... and Save profile... write file format 3 with the fingerprints their
services use (not the deleted predefined ones). Import services... and Load profile... add the file's fingerprints
the list lacks; one with the same key or name (any letter case) counts as had, and the file's services then name
the person's. Replace keeps the person's own fingerprints. Format 2 files are still read, and a file brings in no
predefined fingerprints of its own accord. Tests: test_fingerprint (one new), test_services, test_scan_profiles,
test_service_list, test_service_settings, test_profile_settings, test_fingerprint_settings. Reviewers: one round,
nothing real.

## 2 December 2026: The predefined fingerprints (1.1.63)

Changelist W, part 4. From web research checked against each program's own source code or documentation: Cockpit
(/ping), Grafana (/api/health), Home Assistant (/, its title), Jellyfin (/System/Info/Public, fields Emby lacks),
Nextcloud (/status.php), Node-RED (/, its title) and Proxmox VE (/). Left out because no page and text could be
confirmed from a primary source: DirectAdmin, cPanel, WHM, Plesk, Webmin, Portainer, UniFi Network, Plex, Emby,
Immich, Synology DSM. "DirectAdmin" was taken off the private word list (the owner, Q27). A stored list gets the new
fingerprints, except deleted ones. Tests: test_fingerprint (one new), test_fingerprint_settings (beside the
predefined ones). Reviewers: two rounds; Nextcloud's check no longer needs a field older versions lack; then two
one-value changes (Grafana needs only "database", Home Assistant its title).

## 2 December 2026: More fingerprints, their import and export; the Settings spacing (1.1.64)

Changelist X. Predefined fingerprints now 19: DirectAdmin, Immich, Emby and ownCloud found on the owner's own
servers (each tested with the scanner's conversation against them; Immich behind a front server that hosts several
sites is only seen on its own port, as a scanner asks by address), and cPanel, WHM, Plesk, Portainer, UniFi
Network, Webmin and Synology DSM from published detection rules (nuclei-templates, WhatWeb, Wappalyzer), Plex from
community sources. Nextcloud no longer takes ownCloud (REJECT its productname). Settings > Fingerprints: Export
fingerprints... and Import fingerprints... (the same name replaces, keeping its services; an import says what it
left out); its three dots' menu inside the window. Every dropdown opens below its box (SH_ComboBox_Popup off). The
Settings window by APPLICATION-REQUIREMENTS.md section 2.5: 18 pixels between sidebar and section (was 17), 24
above the buttons (was 23), Restore Defaults at the left under the section, 6 between buttons; the Profile box 200
pixels (was 122); measured at 100% and 200% in every section. README text and its two Settings pictures. Tests:
test_fingerprint (two new), test_settings_window (two new; frames at 105% and 125%), test_fingerprint_settings (one
new). Reviewers: one round, nothing real.

## 2 December 2026: Default ports for fingerprints, the service window reordered (1.1.65)

Changelist Y. A fingerprint has Default ports: lines of ports with their protocol, as a service has (the owner: "in
a way a fingerprint is a service with a conversation"); the 19 predefined ones carry theirs (DirectAdmin 2222, Emby
and Jellyfin 8096 and 8920, ...); files carry them, wrong ports in a file are left out, and a list stored by 1.1.64
(no "ports" at all) gets them while one the person emptied stays empty. The service window reads Group, Name,
Service type, Ports, In profiles; choosing a type fills its default ports while the lines are empty or hold only
what the program filled in, keeps a protocol the person chose, and a type without default ports takes back what was
filled. Tab follows the order, also after + and ×. The port lines are one shared editor (port_lines_editor) with
small square framed buttons, also for the fingerprint window's steps. Tests: test_fingerprint, test_fingerprint_settings
(three new). Reviewers: three rounds; fixed: upgraded lists without default ports, wrong ports in files, filled
ports kept after switching to Generic, cleared ports coming back, a chosen protocol replaced; round 3 nothing real.

## 2 December 2026: Section 2 in every window, the Fingerprints grid (1.1.66)

Changelist Z, after the owner found the fingerprint window breaking APPLICATION-REQUIREMENTS.md section 2 (I had
applied 2.5 to the Settings window only). Measured before (100%): every window but Settings had 11 pixels at the
edges and 6 or 7 above its buttons. Now window_spacing gives every window and dialog box but the main window 12
around and 24 above the buttons (Qt's message boxes through an application-wide filter), 6 between buttons, all
scaled; measured after at 100% and 200% in Settings, the service and fingerprint windows, About, Shut down, Share
Properties, Update available, the name window and a message box. The name window is our own NameDialog. Windows keep
their size (at 100%, so it scales) and place (window_place), the first time centred; the fingerprint window first
and at least 520 by 560, Settings first 960 by 640 and at least 720 by 640, the title bar included (measured after
showing, again once the desktop tells it), never larger than the screen. Square buttons as tall as the fields; the
conversation's steps off their frame. About's licence text flows in paragraphs. Settings > Fingerprints: a grid
(Name, Ports, Protocol, Steps; Ports and Steps sort by number; columns keep their shares) with an info pane
(info_pane, as in Profiles, Services, open the first time) showing the fingerprint as text. Tests: test_fingerprint_settings
(five new), test_settings_window and test_profile_settings adjusted to the new sizes. Reviewers: three rounds; fixed:
numeric sorting, the title bar measured late, sizes kept at 100%, first and smallest sizes kept within the screen.

## 2 December 2026: Profiles, Services columns start at fixed shares (1.1.67)

Changelist AA. Measured from the owner's screenshot (header dividers at 8, 384, 500, 594, 743 pixels): Name 376, Ports
116, Protocol 94, Service type 149 of 735. The columns now start at these shares instead of as wide as their values;
dragged shares stay. REQUIREMENTS.md B10.3.1 item 3. Test: test_profile_settings (one new). No reviewers (one set of
values).

## 2 December 2026: No built-in fingerprints (1.1.68)

Changelist AB. The owner asked for a JSON file of fingerprints to import, not fingerprints built into the program.
Removed: the 19 built-in fingerprints, Restore predefined fingerprints..., Restore Defaults and Delete stored data
putting them back, the bookkeeping of deleted ones, the "(predefined)" renaming and the 1.1.65 port upgrade. A list
stored by 1.1.60 to 1.1.67 (it holds "removed-fingerprints") loses, once, each former built-in fingerprint that is
unchanged (SHA-256 of its stored JSON, with and without ports) and used by no service, and is written back.
REQUIREMENTS.md B10.5 and B10.6 items 5, 6, 8 and 10; D-014. The 19 fingerprints are in the private
scratchpad/fingerprints-all.json, accepted by Import fingerprints.... Tests: test_fingerprint (one new, three
removed), test_fingerprint_settings with fingerprints of their own. Reviewers: two rounds; fixed: the Delete stored
data question still promised fingerprints back.

## 2 December 2026: Services and fingerprints from JSON files (1.1.69)

Changelist AE (with AD). The predefined services, groups and profiles left the code (service_catalog.cpp and .h
deleted, the profiles out of scan_profiles.cpp) for data/services.json (57 services in 11 groups: the 37 of the
catalogue, the 19 of Control Panels and Home Servers, Exim in Email; 9 profiles, All services ticking all 57); the
20 fingerprints are in data/fingerprints.json, each with a service type (Exim SMTP on 25, 465, 587, the others
HTTPS). default_data reads them beside the program (CMake copies and installs them; package-check.sh checks them).
The first start imports both and keeps them only when both were read. Restore Defaults reads the open section's
file and overwrites what it holds; Import only adds; services match by key before name (Web has two HTTP). All
services is a profile like the others. A fingerprint's row reads its port's type (or the fingerprint's), the port
and the fingerprint ("SMTP (25) Exim"), appears as soon as the port is open (Scanner::found) and keeps its plain
form when the conversation fails. Import before Export in both menus; Restore predefined services... and New >
Predefined group gone; no settings or files of older versions are read. REQUIREMENTS.md B6.7, B10.3 to B10.6;
D-015. Tests: test_scan_profiles, test_service_list, test_fingerprint, test_services, test_service_settings,
test_profile_settings, test_fingerprint_settings, test_scan. Reviewers: three rounds; fixed: nothing kept when a
data file cannot be read.

## 2 December 2026: Ticking, Restore Defaults warning, files in Documents, icons (1.1.70)

Changelist AF. Profiles, Services: a click on a group only chooses it (the arrow, Left and Right open and close
it; m_tickChanged gone); tickableChosen and tickChosen give Space (two or more rows: all ticked when one is not,
else none) and the right-click menu's Select and Deselect, the Windows resources as any group, a chosen group for
its rows. Space did nothing when the current row was a ticked Windows resource: it took the opposite of that row
and skipped the Windows resources. data/services.json: All services ticks the four Windows resources. The Settings
window asks before Restore Defaults; its message after it (from 0.0.3, never asked for) is gone. The first start
copies services.json and fingerprints.json to Documents/chrono-ip-scanner (a file there is kept); both Import
windows open there. The icons were white on the light theme: the desktop's Breeze Dark draws them #fcfcfc, and the
program's bundled Qt has no KDE recolouring; the program now sets Breeze or Breeze Dark with its own theme. Every
window checked by eye in both themes on a Breeze Dark desktop (scratchpad/icon-check). Tests: test_profile_settings,
test_service_settings, test_settings_window, test_scan_profiles; REQUIREMENTS.md 5 (item 4), 5.1, B10.3, B10.4.

## 2 December 2026: Import gives back the ticks (1.1.71)

Bug: after deleting every service and importing services.json, All services ticked only the Windows resources:
deleting took the services out of every profile, and Import skipped a profile that was already there.
addNewProfiles now adds the file's ticks a profile of the same key or name lacks, and takes none off. Test:
test_scan_profiles. REQUIREMENTS.md B10.4. No reviewers (the owner).

## 2 December 2026: The Windows resources rows act like every row (1.1.72)

Changelist AH. Ctrl+A and Delete left the four Windows resources rows: they were drawn from code, not kept in the
list. ServiceList now keeps them (ResourceEntry: key, name, group; "resources" in the settings file and in
data/services.json, in the group windows-resources, shown first); a list kept before still shows the four.
Deleted, renamed (Edit, double-click), moved, dragged, exported, imported and restored like any row; several groups
deleted with their rows; a deleted one is ticked by no profile and not scanned; they sort like any row. Found while
checking the owner's steps on a copy of his settings: Import into an empty list left out HTTP 8080 and HTTPS 8443
(matched by name to the HTTP just added from the same file); a name now matches only what was there before. Tests:
test_service_list, test_service_settings (Ctrl+A, Delete, Restore Defaults, rename, move), test_profile_settings.

## 3 December 2026: A fingerprint is a service with a conversation (1.2.73)

Changelist AI, D-016. ServiceEntry carries its conversation (steps); ServiceList has no fingerprint list; the
fingerprint service types, typeName's "Missing fingerprint", servicesUsing, takeFingerprints and the fingerprint
files are gone. data/services.json holds the 20 conversations on their services (Exim: SMTP); data/fingerprints.json
deleted (CMake, package check, first-run copy). requestsOf asks a service with steps as a fingerprint, named after
the service. The service window: "Fingerprint >>" on its own line below the ports, "N steps" beside it, the
conversation (ConversationEditor, from the fingerprint window's steps editor) in a frame below; the window grows by
the frame's height. The info pane shows the conversation. Settings: no Fingerprints section. Version 1.2 (the owner).
Tests: test_fingerprint, test_scan_profiles, test_service_list, test_service_settings (the fold),
test_settings_window; test_fingerprint_settings deleted. Checked as a user: Exim's and MySQL's windows closed and
opened (scratchpad/user-check/fold-run).

## 3 December 2026: Not recognized, TCP for conversations (1.2.74)

Changelist AJ. DeviceService.unrecognized keeps the service whose conversation the port answered but did not match;
the heading reads "HTTPS (8096) Emby, not recognized", the list draws the tail grey (GreyTailRole, RowDelegate), the
XML keeps it (not-recognized). The service window greys "Fingerprint" with "A conversation requires TCP" when every
line is UDP, keeping the steps; requestsOf asks a UDP line as its type. P10 (dark Sample text in the font window)
was no fault: the text is light (#e6e9ec); the check had opened the window at 6 points. Tests: test_fingerprint,
test_device_export, test_service_settings. Checked by eye: the row in both themes (scratchpad/user-check).

## 3 December 2026: The service window in two columns (1.2.75)

Changelist AK, from the owner's own mockup. ServiceWindow: the editor left, "Used in these profiles:" and the list
right, from the top down to OK and Cancel; about 800 wide at 100%; its place kept under service-window/place (the
narrow window's stored size is not taken). "Fingerprint >>>" and "<<<"; opening the conversation grows the window
only by what the left column needs beyond the profiles. Test: test_service_settings. Checked by eye in both themes.

## 3 December 2026: Service window, conversation over the full width (1.2.76)

Changelist AL, from the owner's mockup (resizing the two-column window drew artefacts). ServiceEditor::setBeside puts
the window's profiles beside the fields, as high as they are (the list scrolls); the Fingerprint line and the
conversation follow over the full width, the conversation the only part that stretches. Closed, the window's maximum
height is its content's; the layouts are invalidated before measuring. Spacing: 12, 18 between the columns, 6, 24.
About 600 wide. Test: test_service_settings. Checked by eye.

## 3 December 2026: Opens with the conversation (1.2.77)

Changelist AM, no reviewers (the owner). A service with a conversation opens with it showing (showOwnConversation,
queued once the window stands). A step's fields get the height of its buttons. The window's height is measured for
its width (totalHeightForWidth: the wrapping help text), open or closed; the help text and the steps stay at the top
of the frame, more room below them. Test: test_service_settings. Checked by eye.

## 3 December 2026: Room below the conversation (1.2.78)

Changelist AN, no reviewers (the owner). The frame has no stretch; a stretch below it takes a taller window's room,
above OK and Cancel (the owner's screenshot). Test: test_service_settings (the frame keeps its height).

## 3 December 2026: Service window 640 wide (1.2.79)

Changelist AO, no reviewers (sizes only). 640 wide at 100%; the fields' column stretches, the profiles keep 222 px
(scaled); 16 above the Fingerprint button and 8 below it (spacer items), 12 beside it. Test: test_service_settings.

## 3 December 2026: Fingerprint on and off (1.2.80)

Changelist AP with Q96. ServiceEntry.fingerprintOn ("fingerprint" in files, on when absent); converses() decides
the scan. The service window's button became the checkbox "Fingerprint": ticked shows and runs the conversation, not
ticked folds it away and keeps the steps; greyed on UDP only with its state kept. [×] greyed on the last step. The
info pane reads "Fingerprint (off)". Tests: test_service_settings, test_service_list, test_fingerprint.

## 3 December 2026: The window grows with the conversation (1.2.81)

Changelist AQ. A step line added to a shown window was shown later from Qt's queue, so the window measured itself
without it and the new row took the spare room below the frame. buildSteps now shows the line at once, and
fitClosedHeight changes the open window's height by what a step added or taken away changed, never past the screen's
free area; [×] first gives back what the screen held back. Three reviewer rounds: a width drag no longer changes the
height, and the held-back height is given back. Test: test_service_settings.

## 3 December 2026: New profile starts empty (1.2.82)

Changelist AR with Q97. Profile > New made a copy of the profile on show, as REQUIREMENTS.md said since 1.0.37; the
owner never asked for that. addProfile now starts from a profile with nothing ticked, and B-line 436 says so. Test:
test_profile_settings (new_starts_with_nothing_ticked_and_names_are_checked).

## 3 December 2026: Conversation column and scroll bar (1.2.83)

Changelist AS with P12 and Q98. ConversationEditor holds its steps in a scrolling area as high as its steps up to 8,
from 9 on as high as 8 with a vertical scroll bar; a new step is scrolled into view. The services list got a fifth
column, Conversation, as narrow as the eye's cell, with the owner's chat icon (art/icons-dark/chat.svg and
art/icons-light/chat.svg) on a service whose conversation is active; sorting by it puts those first. The other four
columns share the list's width less that column; stored shares stay four. Tests: test_service_settings,
test_profile_settings.

## 3 December 2026: One row per step (1.2.84)

Changelist AT. In a service window without spare room below the conversation, the first [+] made it two rows taller:
fitClosedHeight raised the window's smallest height first, which grows such a window at once, and then added the
row to that grown height. The height is now read before. Measured with scratchpad/user-check/plus.cpp: 413, 444, 475
(one row is 31). Test: test_service_settings.

## 3 December 2026: Conversation message below the frame (1.2.85)

Changelist AU with Q99 to Q101 and the owner's mockup. A conversation without steps shows one empty step, "Choose…"
as the command box's placeholder, field and buttons greyed; the old rule that one empty SEND step counts as none is
gone, and [×] on the last step gives the empty step back. stepsProblem (fingerprint.cpp) checks the steps alone; the
service window shows its line below the frame while the Fingerprint checkbox is ticked on TCP, in a label laid over
the window (it takes no room), and OK waits for it (isRight). fitClosedHeight invalidates every inner layout first:
a hidden wrapped message no longer leaves room above OK. Tests: test_service_settings, test_fingerprint.

## 3 December 2026: The profiles section remembers its profile (1.2.86)

Changelist AV. showProfile keeps the profile shown under "profiles/shown" at once (OK or Cancel); load() opens with
it while it exists, else with the main window's chosen profile. Test: test_profile_settings
(the_section_opens_with_the_profile_last_shown_there).

## 3 December 2026: Theme options and Apply in Settings (1.2.87)

Changelist AW. themeAsked (app_setup.cpp) reads --dark and --light, the last one winning; Appearance shows that
theme for the run without storing it. Settings has Apply in the button box with OK and Cancel, in the desktop's
order: SettingsWindow::apply does what OK does without closing, renews what Esc and Cancel compare with, and emits
applied, which the main window puts in use. Tests: test_program_start
(the_theme_options_choose_the_theme_at_the_start), test_settings_window
(apply_saves_like_ok_and_keeps_the_window_open); the layout checks take the rightmost button, whichever it is.

## 3 December 2026: Icon buttons for the profile (1.2.88)

Changelist AX, from the owner's mockup. "Profile:" is a label; New, Rename and Delete are square tool buttons after
the dropdown, as high as it and 6 pixels apart, with the new icons profile-new, profile-rename and profile-delete
(grey plus and pencil, red cross) for both themes; Rename and Delete greyed on Default, as the menu items were.
Tests: test_profile_settings (the_profile_buttons_create_rename_and_delete_and_grey_on_default), test_service_settings.

## 3 December 2026: Scan empties the Results list (1.2.89)

Changelist AY, from the owner's report that Scan kept the list of the previous scan. startScan passes emptyFirst to
scanAddresses for the Results list, which clears the model once the scan really starts (after the range check and
after Scan on the long-scan question) and updates the status bar. The Favorites tab and Rescan keep their list; kept
names and comments come back on devices that answer. Test: test_scan
(scan_empties_the_results_list_but_a_wrong_range_does_not).

## 3 December 2026: Show unrecognized and the Details pane handle (1.2.90)

Changelist AZ. View > Show unrecognized (unticked at the first start, remembered) hides in DeviceFilterModel the
service rows with a failed conversation, and a device whose services are all such rows. The Details pane of the main
window sits on the shared InfoPane (now given its pane and its (i) by the user; Profiles, Services uses it too): (i)
at the far right of the tab bar with Print and Save left of it (shown while the pane is open), the five-dot handle,
the closed strip in the list's right margin; View > Show the Details pane follows the (i). The Details table's columns
are Interactive; the Service column was as narrow as its header because the header measured each row when it was
inserted, before its link label was placed (verified: 47 pixels, 69 after measuring with the labels); it is now
measured after filling, or set to the width the person gave it (view/details-service-width). Tests: test_main_window
(show_unrecognized_hides_the_not_recognized_rows, the_details_pane_opens_from_the_i_the_strip_and_the_menu,
the_print_and_save_buttons_stand_on_the_tab_bar, the_details_columns_are_resizable_and_remembered).

## 3 December 2026: Fit columns (1.2.91)

Changelist BA. View > Fit columns, below Lock toolbars, ticked at the first start and remembered
(view/fit-columns). DeviceView keeps each column's own width (<list>/own-widths) apart from its share
(<list>/shares, at first the owner's widths); while fitting, the shown columns are set to their shares of the
viewport on every resize, the sideways scroll bar is off, and a dragged edge takes or gives its room from the next
shown column. Unticked, the own widths come back. Tests: test_main_window (fit_columns_fills_the_list_and_is_remembered,
the first-start widths as shares and as own widths). Reviewers, 4 rounds: the shares in one unit (parts of the
width); a column hidden or shown is no drag; the last column's right edge, the list's edge, snaps back; a column
hidden at the first start gets its first-start width, not 0.

## 3 December 2026: 12 pixels around the list (1.2.92)

Changelist BB, from the owner's red squares. The list's margins in its tab page were reference-program pixels times
the desktop font's ratio (6, 8, 12, 6). MainWindow::placeLists now sets each side so that 12 program pixels lie
between the tab page's frame line (tabPane(), asked of the style with the tab bar and the corner buttons, as the tab
widget asks it) and the list's frame line, whatever the style puts between frame and page; it runs when the page
moves or resizes and when the scale changes. Test: test_main_window (the_list_stands_12_pixels_inside_its_tab, at
100% and 200%). No reviewers: a change of looks only (G-9.3).

## 3 December 2026: The full blue band under a device (1.2.93)

Changelist BC. A row under a device spans the row but the delegate draws it from the Name column on, so a chosen
row was white left of Name (the Status part and the arrow's indent). DeviceView::drawRow now draws the item panel
(chosen or under the mouse) over that part first. Test: test_main_window
(a_chosen_row_under_a_device_is_blue_across_the_whole_row). No reviewers: looks only (G-9.3).

## 3 December 2026: Scan right after Stop starts at once (1.2.94)

Changelist BD, from the owner's screenshot of a window that was not repainted after Scan, Stop, Scan. Cause, measured
with a timing program on his range (Home Servers, 16 at a time, stopped after 8 seconds): Scanner::start waited on
the main thread (QThreadPool::waitForDone) for the stopped scan's checks, 2285 ms. Now each scan has its own thread
pool; a stopped scan's pool finishes its step in m_ending and is dropped once idle, its answers ignored (another
state); only the scanner's destructor waits. Measured again: 0 ms. Reviewer round 1: the two scans together could
open more files than allowed (B10.2), so the new scan's checks first wait, on their own threads, until the stopped
scan's running checks have ended (State::running). Test: test_scan
(scan_right_after_stop_starts_at_once).

## 3 December 2026: No tooltips in the device list (1.2.95)

Changelist BE. Since 0.0.5 the device model gave every cell its own text as a tooltip (a shared folder its
remark); the owner: "Remove them". DeviceListModel::data no longer answers Qt::ToolTipRole; a share's remark stays in
its Properties window. Test: test_main_window (the_list_shows_no_tooltips). No reviewers (G-9.3).

## 4 December 2026: View filters, sticky Expand/Collapse, Apply greyed, Profile dropdown of 16 rows (1.2.96)

Changelist BF. (1) The Profile dropdown showed Qt's default of 10 rows, so 9 profiles, the separator and "Edit
profiles..." needed a scroll bar; now 16 (the owner). (2) Settings: each section emits changed() when a field (or, in
Profiles, Services, the draft) changes; the window enables Apply while a section's hasChanges() is true. (3) The
Expand/Collapse button is a checkable cell drawn pressed in, as the eye; on, every device opens, also those that come
or get their first rows later; remembered as results/expand-all and favorites/expand-all; View > Expand all and
Collapse all set it. (4) The View ticks, worked out with the owner: Show listening (a scanned port open), with Show
recognized and Show unrecognized one step in narrowing it (IndentedMenuStyle draws them indented), Show silent, Show
dead, Show unknown; every shown device shows all its rows; an old Show alive carries over to listening and silent.
Tests: test_main_window, test_settings_window, test_profile_settings, test_service_settings. Reviewer round 1: clean.

## 4 December 2026: Show alive with Only ticks, ports asked, favorites known (1.2.97)

Changelist BG. The owner found that with Quick (no ports) the ping-only results needed Show silent in 1.2.96:
unintuitive. Worked out with mockups: Show alive back on top; Only listening (Only recognized, Only unrecognized two
steps in) and Only silent one step in, narrowing it (IndentedMenuStyle now takes a level). Silent means "ports asked,
none answered": Device::portsAsked, set by the scanner when the profile's ports or shares were asked to the end,
written as ports-asked in the XML (older files: asked when the device has rows). A favorite that does not answer a
Results scan is dead (showProbed checks the Favorites by address). Tests: test_main_window, test_scan,
test_device_export. Reviewer round 1: clean.

## 4 December 2026: View menu tick boxes, the tree never greyed (1.2.98)

Changelist BH. The owner's screenshot of 1.2.97: the View menu's empty tick boxes were invisible again. Cause,
verified with a scratch program: the per-menu IndentedMenuStyle, a QProxyStyle without a base, draws with a fresh
QFusionStyle, not the program's ScaledStyle, so ScaledStyle's outline of the tick box (dark desktops) and its scaling
were skipped. The indentation now lives in ScaledStyle::drawControl (indentedMenuItem()); the View menu keeps the
program's style. Q147 (the owner): nothing greyed; ticking an item ticks the items above it, unticking one unticks
those below. Reviewer round 1 asked to tidy ticks saved by 1.2.97 at start; the owner declined. Tests: test_main_window,
test_settings_window. Open: Q148, whether Only recognized / Only unrecognized also filter the rows under a device.

## 4 December 2026: Only recognized and Only unrecognized filter the fingerprint rows (1.2.99)

Changelist BI. The owner's screenshot of 1.2.97: Only recognized still showed "not recognized" rows. Rule (the owner,
Q148 to Q152): the two ticks keep the devices with such a fingerprint (a plain-only device disappears) and, under a
kept device, hide the fingerprint rows of the unticked kind; plain rows and shares stay ("I'd pick a profile that
tests port 80 separately and with a fingerprint"). DeviceFilterModel::filterAcceptsRow judges the child rows. Test:
test_main_window (the_only_ticks_narrow_show_alive). Reviewer round 1: clean.

## 4 December 2026: The Only ticks side by side (1.2.100)

Changelist BJ. Worked out with the owner through the port-25 scenarios (Exim, not Exim, every SMTP server, port
closed): the nested tree let Only recognized work through Only listening and kept going wrong; flat, each tick adds
its own rows and no tick changes another. DeviceFilterModel::shows() and rowShown(); the menu links only Show alive
to the four. Test: test_main_window (the_only_ticks_narrow_show_alive, with the port-25 cases). Reviewer round 1:
clean.

## 4 December 2026: Shortcuts for the Show and Only ticks (1.2.101)

Changelist BK. The owner's letters on Ctrl+Shift (Ctrl+A is select all, Ctrl+S Save as); Show unknown on Alt+Shift+U
(the owner). Checked first: IBus is installed here but not running, so Ctrl+Shift+U reaches the program; where IBus
runs, its Unicode hotkey is Ctrl+Shift+U. Test: test_main_window (the_show_and_only_ticks_have_their_shortcuts).
Reviewer round 1: clean.

## 4 December 2026: Only listening without fingerprints, Favorites unfiltered (1.2.102)

Changelist BL. The owner's screenshot of 1.2.101: Only listening with Only recognized still showed "not recognized"
rows, because 1.2.100 made Only listening every open port (a miscommunication). Now Only listening is the open ports
without a fingerprint (and shared folders); the four Only ticks never overlap; every open port is listening,
recognized and unrecognized together. The View ticks no longer filter the Favorites list (its statuses are from the
last scan; the owner thought his favorites were lost). Test: test_main_window. Reviewer round 1: clean.

## 5 December 2026: The layered Only ticks (1.2.103)

Changelist BM. The owner: the flat Only ticks toggled only "when in use", which never matched how he speaks of them.
Back to the layered menu: Only listening and Only silent under Show alive, Only recognized and Only unrecognized under
Only listening. A level filters only once a tick right under it is on: Show alive alone shows every alive device
(Quick included); Only listening alone every open port; a fingerprint tick only the rows of its own kind (no plain
rows, no shares: the difference from 1.2.99). A fingerprint tick ticks Only listening; unticking Only listening
unticks both. Test: test_main_window.

## 5 December 2026: One row per port for fingerprints (1.2.104)

Changelist BN. The owner's screenshot of 1.2.103: ports 80 and 443 showed a "not recognized" row for every
fingerprint tried (Immich, Nextcloud, ownCloud), noise Only listening could not hide. Now `answered()` in
`service_probe.cpp` makes one row per port for the fingerprints: the ones that matched, or one "HTTPS (443), not
recognized" row once every conversation on it failed; while one still runs, one plain row. Rows saved before load as
they are; their text no longer names the fingerprint. Tests: test_fingerprint (one_row_per_port_for_the_fingerprints),
test_device_export, test_main_window.

## 5 December 2026: The Windows twin set up (changelist BO, no new version)

The owner: the program now does more than the reference program, so it should run on Windows too (D-017). Made
C:\c++\chrono-ip-scanner on the Windows twin; delivery.conf names the twin; PROJECT-RULES item 2 says yes; build.bat
from the master (with the Noto fonts' licence beside the program) and packaging/chrono-ip-scanner.iss after
chrono-viewer's, with an icon made from art/chrono-ip-scanner.svg. Checked on the Windows twin: Qt 6.10.2 for MSVC 2022,
with Qt DBus; Inno Setup is there (the owner).

## 5 December 2026: Chrono IP Scanner on Windows (1.2.105)

Changelist BP. Beside the Linux code, chosen at build time (D-017): MSVC's own warning flags; D-Bus on Linux only;
ping through IcmpSendEcho; the port scan's socket calls in one place each (Winsock and WSAPoll on Windows, a budget of
16384 outgoing ports instead of the open-files limit); MAC addresses from GetIpNetTable2; shares and the date
through NetShareEnum and NetRemoteTOD, waited for at most the tool time; shutdown through shutdown.exe, connected as
the named user first (WNetAddConnection2); Tools: a console window, ping -t, tracert, mstsc, shares as
\\address\share; the updater runs the downloaded setup once the program has closed. MSVC found four shadowed names
and a char cast, fixed. build.bat puts data\services.json beside the program and builds no tests. The Windows
setup was built on the Windows twin. Tests (Linux): fingerprint, scan_parts, resources, release_check,
scan_profiles, device_export, scan, shutdown, update, device_actions, main_window: all pass.

## 5 December 2026: A self-contained Windows program (1.2.106)

Changelist BQ. The owner: the program opened with a console window on Windows, unlike every other chrono program.
Checked: the .exe was a console program (PE subsystem 3) and carried no icon. Now WIN32_EXECUTABLE ON and
packaging/chrono-ip-scanner.rc with the icon, as Chrono Vault and Chrono Viewer have. Test: test_program_start.

## 5 December 2026: Every frame line at every scale (1.2.107)

Changelist BR. The owner: on Windows the tab pane's frame lines came and went per step of the program's scale.
Verified causes, at a screen ratio of 1: the pane's rectangle, asked at 100% and rounded outward, stood a pixel past
the tab widget, so its right line was cut off; the frame's one-pixel pen shrank or grew with the scaled painter, so it
was drawn lighter below 100% and two pixels wide above. Now the tab pane and its page are placed, and its frame
drawn, at their real size, as the frames of lists already were; and the scaled painter puts the middle of the 100%
edge pixels on the middle of the real ones, so the edge lines of other controls land inside them. Test:
the_tab_pane_keeps_its_frame_lines_at_every_scale (80-115%), passing on Linux and on the Windows twin; also
test_main_window, test_settings_window, test_service_settings, test_profile_settings.

## 5 December 2026: Keyboard shortcuts for every action (1.2.108)

Changelist BS, D-018. Settings > Keyboard shortcuts, after Chrono Viewer's page: every action (53: the menus, the
toolbar's Scan, Pause, IP and C, the right-click menu with its Tools, Copy and Advanced) under its heading, each key
on its own line with x, one + per action; the key box takes the next key, Escape cancels it (as in Chrono Viewer);
a key in use is asked first, naming both actions with their heading (round 1 found the bare words ambiguous: "IP",
"Save as..."). Help > Keyboard shortcuts... opens the page. The Copy items became actions; a key does what the menu
item would do (Add to favorites on Results only, Delete on Favorites only, Rescan not while scanning, nothing without
a chosen device). Keys kept in [shortcuts] only where they differ from the defaults. Tests: test_keyboard_shortcuts
(new), test_device_actions, test_main_window, test_settings_window. Reviewers: round 1 one finding (fixed), round 2
nothing.

## 5 December 2026: Every shown text translatable (1.3.109)

Changelist BT and the owner's order of the same day. Part A section 6 (Poedit from the start) was a requirement from
the beginning; S1 made the target update_translations but nothing ever ran it, and translations/ stayed empty. Now:
three agents read every code file. Local tr() helpers outside classes in src/core (6 files), device_tools and
service_details were invisible to lupdate: now QCoreApplication::translate. Joined sentences became one text with %1
(the status bar, Printer: %1), counts %n strings (18). Print and export columns are matched by their names in one
context, so a translation cannot drop a column. The shortcut page's menu words use the menus' own context.
translations/: chrono-ip-scanner.ts and .pot (435 texts) and chrono-ip-scanner_en_US.po (the US English singular and
plural of the 18 counts), compiled into the window library; setUpApplication installs US English for the program and
the tests. Found: 1.2.108 shipped with test_service_settings failing (its sidebar list); fixed. Version 1.3 (the
owner). Tests: all 22 pass; Windows compiles clean. Reviewers: round 1 nothing.

## 5 December 2026: Twelve languages (1.3.110)

Changelist BV, with BU, and the owner's answers to Q185 to Q188 (D-019). UK English, Spanish, Portuguese (Portugal),
French, German, Dutch, Italian, Norwegian Bokmål, Swedish, Finnish, Danish and Japanese: one translator agent per
language, then three checkers (38 fixes). The Language list names each language in its own language. Qt's own texts
come with each language: Qt's files, and our own translation of the 703 Qt texts the program shows for pt_PT and nb,
which Qt does not have. Noto Sans JP comes beside the program and is used only when the computer has no Japanese
font. test_translations checks every text, placeholder and file filter of every language. Found: four translator
notes on the wrong text (fixed); the Scan button cut off longer words, now it widens for them. The keyboard
shortcuts page keeps its keys beside their buttons (BU).

## 4 December 2026: The language changes at once (1.3.111)

Changelist BW. A language chosen in Settings > General no longer waits for a restart: language_switch swaps the
program's and Qt's translations while the program runs, and every window sets its texts again when Qt tells it the
language changed (showTranslated: each text is written once, set when the window is built and again after a change).
The main window, the lists, the Details pane, the Settings window and its sections, the About box and the update
window follow; the update messages are made in the language in use whenever they are read, and Generic, the service
type, too. Cancel puts back the language shown before. test_language_change checks it.

## 4 December 2026: The dropdowns widen for the new words (1.3.112)

Q190. After a live change to Dutch, "Dagelijks" was cut off in Check for updates: a Qt dropdown measures its width
once, when it is first shown. Check for updates and the NetBIOS names charset now measure again when their words
change; test_language_change checks that every word fits.

## 4 December 2026: Misc split up, the language in use first (1.3.113)

Changelist BX, Q191 to Q193. Settings > Misc is gone: SSH, Telnet, FTP and HTTP are in a new section, Apps, last in
the sidebar after Keyboard shortcuts; Alternate background color in tables stands below the Theme buttons and
Delete stored data last in General; NetBIOS names charset last in Performance. The settings keys are unchanged, so
every saved value stays. The Language list shows the language in use first, a line, then the others by name, and
keeps that order while languages are tried. In the 12 language files the moved texts took their new section as
context and "Misc" became "Apps".

## 5 December 2026: App links and the "Factory reset" heading (1.3.114)

Changelist BZ (topic Q195, D-020) with BY folded in. Settings > Apps holds app links: one card per link with a ⋮
menu (Edit, Make default for, Delete) and Add application; a link opens the services it ticks (named services under
their types, or a whole type) with a program and options holding values such as {ip}, or with the operating
system's associated application for HTTP, HTTPS and FTP. Each service has one default: a double-click opens it, the
right-click menu lists every link. The service's window has "Application:" below Ports. The four old programs are
ready-made links; a chosen program carries over. Settings > General shows "Factory reset" above Delete stored data.
New tests: test_app_links, test_app_links_settings; the service menu tests follow the app links. The push scan
stopped 1.3.114 (a made-up address in the example was a private word), so it is delivered as 1.3.115 with a
documentation address (192.0.2.20).

## 5 December 2026: The app cards' three dots on a circle, a double-click edits (1.3.116)

Changelist CA. The ⋮ of each card in Settings > Apps is the round button of Profiles, Services (large bold dots,
28 pixels at 100%, a circle under the mouse, no menu arrow); its menu opens right-aligned under it. A double-click
anywhere on a card opens its Edit application window. test_app_links_settings checks the round button and the
double-click.

## 5 December 2026: Hyphens in every package name; the updater finds the Windows setup (1.3.117)

Changelist CB (D-021). The packages are chrono-ip-scanner-<version>-linux-x86_64.deb and .rpm and
chrono-ip-scanner-<version>-windows-x64-setup.exe (build.sh, release.sh, build.bat, the .iss). The updater reads
only the ending: its extra check for a name starting with chrono-ip-scanner_ kept every Windows install from finding
an update. Copies of 1.3.116 and older are updated by hand once. test_release_check checks the Windows setup and that
the old names are no longer taken.

## 6 December 2026: The package names without the system (1.3.118)

Changelist CC (D-021). The packages are chrono-ip-scanner-<version>-x86_64.deb and .rpm and
chrono-ip-scanner-<version>-x64-setup.exe: -linux- and -windows- are gone (build.sh, release.sh, build.bat, the .iss,
the updater's endings, the tests).

## 6 December 2026: The service names line up (1.3.119)

Changelist CE. A service without an icon of its own had a blank 16-pixel icon, while the real icons grow to the
list's 21 pixels, so its name started 5 pixels to the left. The blank is now larger than any icon size and shrinks to
the list's, so every service name starts at the same place at every scale. Test:
test_main_window::the_service_names_line_up_with_or_without_an_icon.

## 6 December 2026: POST and SHOW; VMware ESXi with its version (1.3.120)

Changelist CG (D-022). A conversation can POST a body to a page and SHOW a value of the reply after the service's
name. The program's services file holds VMware ESXi in Home Servers (21 services with a conversation, 58 in all): a
POST of RetrieveServiceContent to /sdk, ACCEPT <name>VMware ESXi</name>, SHOW <fullName>VMware ESXi . A device file
keeps the shown value. The four new texts are in every language. Tests: test_fingerprint (the words, the checks,
shownValue, a POST with its body and length, a SHOW that finds nothing), test_service_settings, test_scan_profiles,
test_service_list. A SHOW value also ends at a double quote and a comma. The Documents copy of services.json
is renewed when the program's file changed and the person did not change the copy; an older copy stays as
services.json.old.

## 6 December 2026: The masters' package names (1.3.121)

Changelist CH (D-021, item 5). build.sh and release.sh are the masters' copies, the .iss and build.bat give
-setup.exe (both done in the owner's rules chat); the updater looks for -amd64.deb, -x86_64.rpm and -setup.exe.
Copies from 1.3.118 to 1.3.120 are updated by hand once. Tests: test_release_check, test_update.

## 6 December 2026: A tick turns Apply on (1.3.122)

Changelist CI. A tick in the list of Settings > Profiles, Services saved itself with the draft's signals muted, so
Apply never heard of it; the section now says so itself. The profile keeps its own order, so a tick taken back
matches what is saved and Apply is greyed again. Test: test_service_settings
(a_tick_in_the_list_turns_apply_on_and_off), with test_scan_profiles, test_main_window and test_settings_window.

## 7 December 2026: The About box's lines as high as the icon (1.4.124)

Changelist CJ. The name, the copyright and the link beside the icon were stacked from its top with Qt's own spacing.
They now stand together exactly as high as the icon, as in Chrono Vault: the name at its top, the link at its bottom,
the copyright in the middle between the middles of those two, also after a change of the scale. Tests: test_about
(the_three_lines_are_as_high_as_the_icon), test_language_change.

## 7 December 2026: Room between the About box's icon and the licence text (1.4.125)

Changelist CK. With the lines as high as the icon, the licence text stood almost against it. Now 13 pixels at 100%
lie between them, as in Chrono Vault, scaled with the program. Test: test_about
(the_three_lines_are_as_high_as_the_icon), test_language_change.

## 7 December 2026: The About box's lines 16 pixels from the icon and the licence text (1.4.126)

The owner's screenshot: 16 empty pixels between the icon and the three lines, 16 between the link's last visible row
(its underline) and the licence text, which stays 17 below the icon. The icon and the lines now share one header that
places them; the link's last visible row is measured by drawing its text. Test: test_about
(the_lines_stand_16_pixels_from_the_icon_and_the_licence_text), also on the real screen; a grab matches the owner's
screenshot to the pixel.

## 7 December 2026: The README revised (1.4.126)

Changelist CL. The README brought up to 1.4.126: Windows and the 13 languages; fingerprints with their steps (POST
and SHOW included) and the 21 that come with the program; the View menu's layered Only ticks; Settings in its five
sections, with Profiles and services, the service window and Apps described in full. Ten pictures, made with
made-up devices on documentation addresses and the program's own defaults: seven renewed, three new
(only-recognized-dark, service-fingerprint-dark, apps-light).

## 7 December 2026: The About box follows the application requirements, section 6 (1.4.127)

Changelist CM. The About box now has the measures, font and colours of APPLICATION-REQUIREMENTS.md section 6: an 18
pixel margin, an 80 pixel icon with the lines 18 after it (the name's top at the icon's top, the link's underline on
its last row), 18 to the licence field of 629 x 302 with 12 inside its border, its own scroll bar 6 beside it (18 wide,
always shown, arrows at both ends), 24 to the buttons (150 and 100 by 36; Close the default), the answer 16 after the
check button in 360; first and smallest size 689 x 496. 11 points, the name bold at 1.4 times; the eleven colours of
both themes, following a change of theme while open. The licence text has the focus; Home and End go to its start and
end. LICENSE itself no longer breaks its sentences, and the box shows that file and nothing else. Tests: test_about
(measures at 100%, enlarged and at 150%, font, colours of both themes, keyboard, licence text); test_main_window checks
the box once it is centred again after showing (its odd width left the first guess 3 pixels off). Reviewers: one round,
nothing real found. The README's About picture renewed.

## 7 December 2026: The About box builds on Windows (1.4.128)

Part of changelist CM. The Windows build of 1.4.127 stopped on a warning treated as an error: the faded button text's
alpha was given as a double where Qt takes a float (about_box.cpp). Now 0.45F. Test: test_about.

## 1.4.129 (2026-12-08): The Windows icon made from art/ at every build

The Windows program file and the setup take their icon from `packaging/icons/chrono-ip-scanner.ico`, made from `art/chrono-ip-scanner.svg` at every Windows build by `src/tools/icon_maker.cpp` (Chrono Viewer's), instead of the stored `art/chrono-ip-scanner.ico`, which left git and stays on disk (G-51, the owner, 8 December 2026).
