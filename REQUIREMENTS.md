# Requirements of Chrono IP Scanner

Chrono IP Scanner is a Linux network scanner. Part A holds the requirements of every chrono program (a copy of
the shared application requirements). Part B holds the requirements of this program.

# Part A: Application requirements

These requirements apply to every chrono program. The Settings window, the About window, the theme, UI scaling, the
updates and the factory reset follow the shared document `application-requirements.md` (Settings window and About
window); where a line below differs from it, that document wins (the owner, changelist CO, 12 December 2026).

---

## 1. Single instance

On start, the application checks whether another instance is already running. If it is, the application brings
that running instance to the foreground and closes itself.

---

## 2. Window or dialog box

The application has two kinds of windows, and each kind follows its own rules. On Windows this difference is
clearly defined; on Linux it is less clear, so this section defines it.

| | Dialog box | Window |
|---|---|---|
| **Purpose** | Tells or asks the user one thing | A place where the user works |
| **Typical content** | A message, a confirmation or an error, with one or a few buttons | More than a message: lists, tables, trees, text fields |
| **Amount of content** | Known in advance; it always fits | Variable; it can grow beyond any fixed size |
| **Size** | Fixed | Resizable |

**The test:** if the user would ever want more room to see the content, it is a window. Otherwise it is a dialog
box.

Any window that holds content of a variable amount, such as a list or a text field with variable text, must be
resizable.

---

## 3. Windows

1. The main application window remembers its size and position, and restores them at startup.
2. Every other window inside the application also remembers its size and position, and restores them when it
   opens again.
3. This applies to windows only, not to dialog boxes.
4. A window opens centered on the main window the first time, or centered on the desktop when the main window is
   not visible; after that at its stored size and place.

### 3.1 Starting fresh: `--reset`

1. Started with the command-line option `--reset`, the program starts as if it was just freshly installed.
2. Everything it stored is removed before it reads anything: the favorites, the names and comments given to devices,
   the scan ranges, Settings > General, every window's size and place, the columns and the toolbars.
3. From then on everything is recorded again as normal.

### 3.2 Choosing the theme: `--dark` and `--light`

1. Started with `--dark`, the program shows the dark theme; with `--light`, the light theme; whatever Settings >
   General says (the owner, 3 December 2026). When both are given, the last one wins. With `--reset` the reset comes
   first, then the theme.
2. It holds for that run only: the stored theme is not changed. Settings > General shows the option's theme as chosen;
   pressing OK or Apply there stores it, as it stores whatever is shown.
3. When the program is already running, a second start only brings it to the front (section 1); the option does
   nothing then.

---

## 4. Dialog boxes

| # | Rule |
|---|---|
| 1 | A dialog box has a fixed size. |
| 2 | It has no minimize or maximize button, only a close button. |
| 3 | It opens centered on the main application window, or centered on the desktop when the main window is not visible. |

---

## 5. Settings window

The Settings window is the only part of the application that differs from the reference program.

All chrono programs share a similar Settings window:

1. **Left:** a sidebar with the sections.
2. **Right:** the content of the selected section, starting on the top line of the sidebar and ending on its
   bottom line.
3. **Margin:** the window has a margin of 12 pixels (at 100% UI scaling, scaled with it) on all four sides: the
   sidebar starts 12 pixels from the left and top edges; the sections and the buttons end 12 pixels from the right
   edge, and the buttons 12 pixels from the bottom edge (the owner, 2 December 2026). The spacing standard of
   APPLICATION-REQUIREMENTS.md, section 2.5, holds in it (the owner, 2 December 2026): 18 pixels between the sidebar
   and the section, 24 above the buttons, 6 between two buttons that belong together; Restore Defaults stands at
   the left, where the section starts, OK, Apply and Cancel at the right, in the order of the desktop's own dialogs
   (the owner, 3 December 2026). Every dropdown of the program opens below its
   box (unless the screen has no room there). Section 2 of the application requirements (window or dialog box, a
   window keeps its size and place and opens centred the first time, a dialog box is fixed and centred, the spacing
   standard) holds in every window and dialog box except the main window, Qt's message boxes included; the name
   window (New group, Rename group, New profile, Rename profile) is a dialog box of our own. Every message box of the
   program is a CMessageBox (D-025), a dialog box of our own and a complete drop-in replacement for QMessageBox: every
   member, call and behaviour of QMessageBox, laid out by the spacing standard, and a fixed size that scales with the
   program up and down, wrapping as QMessageBox wraps at 500 pixels at 100% unless a box asks for another width, never
   wider than 90% of the screen, with the program's icons (the owner, changelists CZ, DA, DD and DE). Sizes at 100%,
   scaled, are content, without the title bar and frame (D-023): Settings first and at least 760 by 596, the height at which
   the sidebar and the Factory reset frame end on the same row (the owner, changelists CU and CW, 12 December 2026); the service
   window first 640 wide, as high as it needs (the owner, 3 December 2026). The About box's licence text flows in paragraphs and wraps with the
   window.
4. **Restore Defaults** first asks, titled "Restore defaults", "Restore the default values on this page?", with
   Restore Defaults and Cancel (Cancel is what Enter chooses); Cancel changes nothing. No message follows it.
   The title is `Chrono IP Scanner - Settings`, without the version. The Settings window is a window: minimize,
   maximize and close. Cancel, Esc and the close button warn when something is not saved, titled "Unsaved changes",
   "Save the changes you made in Settings?", with Discard on the left, Save and Cancel on the right
   (application-requirements.md, section 5.3).
5. **Apply** does exactly what OK does, and leaves the window open (the owner, 3 December 2026): it saves every
   section and puts it in use, and asks first about an edit not saved yet, as OK does. It is greyed while no change
   is pending (the owner, 4 December 2026): a change in any section enables it, setting it back greys it again. After it,
   Cancel takes back only what changed since that Apply, and OK saves the rest and closes.

### 5.1 General section

The first section of the Settings window is **General**. It holds at least these settings:

| # | Setting | Values | Default |
|---|---|---|---|
| 1 | Language | The available translations | The computer's language when the program has it, else US English |
| 2 | Theme | Light, Dark, Follow the system | Follow the system |
| 3 | UI scaling | A slider from 50% to 200% that scales the entire UI (see section 7) | 100% |
| 4 | Check for updates | Daily, Weekly, Monthly, Quarterly (3 calendar months), Never, with Check Now to its right (see section 11) | Daily |
| 5 | Factory reset | Delete All Settings: asks with Reset and Cancel, deletes every settings file and the folder chrono-ip-scanner in Documents, and restarts | |

Each setting is a heading in the normal font with a frame under it. Every icon is the program's own, in the theme in
use, the message boxes and Qt's file dialogs included; nothing comes from the desktop's icon theme. Every colour is
one of the 51 named colours of the shared palette (APPLICATION-REQUIREMENTS.md, section 3.9.2); the slider and
the number boxes are drawn from them too (changelist CQ).

![Example: the minimum required for Settings > General (Chrono Rename)](images/settings-general-example.png)

*Example: the minimum required for Settings > General (Chrono Rename)*

---

## 6. Translations

1. The application supports multiple languages through PoEdit from the start.
2. Initially, development uses US English only. US English is the primary language.
3. Translations into other languages are added later.

---

## 7. UI Scaling

The UI Scaling slider:

1. Ranges from 50% to 200%.
2. Has a tick mark at every 25%: 50, 75, 100, 125, 150, 175 and 200%.
3. Moves up or down in steps of 5%.
4. Defaults to 100%.

What scales:

1. The main application window scales its content but keeps its own size.
2. Every other window and every dialog box scales completely: its content and the size of the window itself.
3. Scaling works in both directions: scaling up makes every window other than the main window, and every dialog box,
   larger; scaling down makes it smaller by the same measure.

> [!WARNING]
> **This is trickier than it looks.**
>
> 1. Do **NOT** trust your own judgement. Look at how Chrono Rename does this.
> 2. This is **NOT** just a matter of resizing fonts!
> 3. Again: **DO NOT JUDGE THIS ON YOUR OWN!** Read the full implementation in Chrono Rename. Do not glance at it
>    and think you can figure it out yourself. You can't!

---

## 8. Fonts

1. The application uses the Noto Sans fonts.
2. The Noto Sans fonts are included in the installation package.

---

## 9. License

1. The license is AGPL-3.0.
2. The license text file is included in the installation package.

---

## 10. About box

> [!NOTE]
> "About box" is the customary name, but the About box is a **window**, not a dialog box: it holds the license
> text, whose length varies (see section 2). So it can be resized and remembers its size and position, like every
> window (see section 3).

1. Every chrono application has an About box that opens with the F1 keyboard shortcut.
2. The About box shows the project name, the version number and the copyright notice.
3. If the project has a GitHub repository, the About box also shows a link to that repository and a
   "Check for Update" button. The licence field is 580 by 286 pixels at 100%, the window 640 by 480; the answers
   beside Check for Update are at most 320 pixels wide.
4. The About box shows the full license text in a scrollable text box.

![Example: the About box (Chrono Vault)](images/about-box-example.png)

*Example: the About box (Chrono Vault)*

---

## 11. Updates

### 11.1 Automatic check

1. The automatic check runs shortly after the start when the interval chosen in Settings > General has passed since
   the last check that GitHub answered, and then every hour while the program runs.
2. A failed automatic check stays silent and is tried again later.
3. "Never" means no automatic check.

### 11.2 Manual check

The **Check for Update** button in the About box and **Check Now** in Settings > General always check, even when the
setting is "Never".

### 11.3 How an update is found

1. The program knows how it was installed: from the `.deb`, from the `.rpm`, or by the Windows setup.
2. It reads the releases on GitHub and offers the newest release above its own version, compared number by number,
   that carries the file for that install:

   | Installed from | File in the release |
   |---|---|
   | Debian package | `-amd64.deb` |
   | Red Hat package | `-x86_64.rpm` |
   | Windows setup | `-x64-setup.exe` |

3. A copy that was not installed by an installer is never updated this way, and says so.

### 11.4 The offer

1. An **Update available** window says which version is available and which version the user has.
2. It has a link to the release notes on GitHub, **Skip This Update** alone on the left, and **Update** (the default)
   and **Close** on the right. No text of the update names the program (application-requirements.md, 11.7).
3. A skipped version is not offered again by the automatic check.
4. When the automatic check finds an update, the window waits until the main window is on screen, and it never takes
   the keyboard from someone who is typing.

### 11.5 The download

1. The download goes to the Downloads folder, shows its progress and only **Stop**; Stop removes the partly
   downloaded file, closes the box and says so in a box of its own, **Download stopped**.
2. It is checked against GitHub's SHA-256 fingerprint of the file. A file that does not match is never kept or
   installed.

### 11.6 Installing

1. **Linux:** the update is installed through the system's own software installer, which asks for the password
   itself. While it installs, the box **Installing update** has only **Cancel**, and a cancelled installation says
   so in a box of its own, **Installation cancelled**. Then **Update complete** offers **Restart** and **Later**:
   1. **Restart** ends the program through its one restart function and starts the new version.
   2. **Later** closes only that window. The program keeps running the old version until it is started again;
      any later check brings the window back with Restart.
2. **Windows:** the program closes, then the setup runs and starts the new version.

### 11.7 Privacy

The requests to GitHub carry only the program's name and version.

### 11.8 Answers in the About box

The About box shows the other answers itself: checking, already up to date, GitHub could not be reached, and not
installed with an installer.

---

# Part B: Chrono IP Scanner

## B1. Principle

1. Chrono IP Scanner has the functionality and the window layout of the reference program, a well-known network
   scanner for Windows: the same windows, menus, toolbar, columns, right-click menus and behaviour.
2. What differs: the icons, colours and fonts are our own; the Settings window is the chrono Settings window (Part A,
   section 5); features of the reference program that only serve its maker's other products or website are left out
   (B11).
3. Labels, menu items and short texts follow the reference program's wording. Longer explanatory texts say the same
   in the same tone, in our own sentences.
4. The program runs on Linux and on Windows (the owner, 5 December 2026, D-017; before that Linux only).
5. Our own additions, which the reference program does not have: the scan profiles (B5.7, B10.3) and the
   services list with its service types (B10.4).

## B2. Main window

1. Title: "Chrono IP Scanner". At the first start the window has the reference program's size (1060 by 760 pixels
   outside, at text of the desktop's size and 100% UI scaling, as Chrono Rename measures its reference); afterwards
   the size and place it had when it closed (Part A, section 3). Every part stands at the reference program's place.
2. From top to bottom: the menu bar; the toolbar; the range box with the Search box on its right and, between them,
   the label "Profile:" and the Profile dropdown (B5.7); the tabs Results and Favorites; the list of devices; the status bar.
3. Only the list grows and shrinks with the window; the other parts keep their height.

## B3. Menus

| Menu | Items (shortcut) |
|---|---|
| File | Scan from file... · Load favorites... · Save as... (Ctrl+S) · Print preview... · Print... (Ctrl+P) · Exit (Ctrl+F4) |
| View | Expand all (Ctrl+Num +) · Collapse all (Ctrl+Num -) · Show alive (Ctrl+Shift+A) · Only listening (Ctrl+Shift+L) · Only recognized (Ctrl+Shift+R) · Only unrecognized (Ctrl+Shift+U) · Only silent (Ctrl+Shift+S) · Show dead (Ctrl+Shift+D) · Show unknown (Alt+Shift+U) · Show miscellaneous toolbar · Show action toolbar · Lock toolbars · Fit columns · Show the Details pane (Ctrl+B) |
| Settings | Options... |
| Help | Open the support page · Keyboard shortcuts... · About... (F1) |

1. Separators stand where the reference program has them: File after Scan from file, after Save as and after
   Print; View after Collapse all, after Show unknown, after Show action toolbar and after Fit columns.
2. Save as, Print preview and Print are greyed while the list is empty; so are Expand all and Collapse all.
3. Show alive, Show dead, Show miscellaneous toolbar, Lock toolbars and Fit columns are ticked at the first start; the
   Only ticks, Show unknown, Show action toolbar and Show the Details pane are not. Every tick is remembered.
4. The Show ticks choose which devices the Results list shows (our own addition, the owner, 4 December 2026); the
   Favorites list is never filtered by them: it shows every favorite with all its rows.
   The Only ticks are layered (the owner, 5 December 2026): Only listening and Only silent one step in under Show
   alive, Only recognized and Only unrecognized two steps in under Only listening. They examine the service rows; a
   device row shows while one of its rows shows. A level filters only once a tick right under it is on:
   1. Show alive: every device that answered. With neither Only listening nor Only silent ticked, every alive device
      with all its rows, a Quick result too.
   2. Only listening: the devices with an open port. With neither tick under it, every open port: the rows without a
      fingerprint, the fingerprint rows and the shared folders.
   3. Only recognized: under Only listening, only the fingerprint rows that matched ("SMTP (25) Exim").
   4. Only unrecognized: under Only listening, only the fingerprint rows that did not match (B6.7). With either of
      the two ticked, the rows without a fingerprint and the shared folders are hidden.
   5. Only silent: the devices whose ports were asked and none answered. A device whose ports were not asked (a
      profile without ports, such as Quick) is neither listening nor silent, so it is hidden once Only listening or
      Only silent is ticked.
   6. Ticking a tick ticks the ticks above it; unticking one unticks the ticks under it; nothing is greyed.
   7. Show dead and Show unknown: the devices of that status (B6.5).
   The status bar, Save as and printing are not changed by the ticks.
4a. The Details pane stands right of the list, as the info pane of Settings > Profiles, Services (B10.3.1, item 13):
   an (i) button at the far right of the tab bar opens and closes it, with View > Show the Details pane; a handle
   between list and pane (8 pixels wide to the mouse, five dots) drags it wider or narrower and closes it when dragged
   past its least width; a strip in the margin right of the list, or of the pane while it is open, which never makes
   the list narrower, opens or closes it when its tab is clicked (B10.3.1, item 13). Ctrl+B opens and closes it too
   (the owner, changelist CY), and the info pane of Settings > Profiles, Services (changelist DB). Open or closed and its width are remembered. Its Print and Save
   buttons stand on the tab bar left of the (i), only while the pane is shown (the owner, 3 December 2026). It opens
   outward as in B10.3.1, item 13a (D-024). The
   Service and Details columns of its table can be dragged wider or narrower; Service starts as wide as its names,
   and a width given to it is remembered.
5. Options... opens the Settings window (B10).
6. Help > Open the support page opens the program's GitHub repository,
   `https://github.com/rob-vandenberg/chrono-ip-scanner`, where its README is read; it is our counterpart of the
   reference program's Contents, which is not built. About... (F1) opens the About box (B12).

## B4. Toolbar

The miscellaneous toolbar, from left to right:

| Button | Tooltip | What it does |
|---|---|---|
| Scan (large, with its label) | Scan | Scans the ranges in the range box; the Results list is emptied first. While a scan runs it becomes Stop, which ends the scan; Scan right after Stop never makes the window wait for the stopped scan: Scan turns into Stop and the list is emptied at once, and the new scan's first answers come as soon as the stopped scan's checks have ended their current step (about two seconds), so the two scans never open more files together than one may (B10.2). |
| Pause | Pause | Pauses the running scan; pressed again, the scan goes on. Greyed while no scan runs. |
| IP | Subnet of this machine will be scanned | Puts the subnet of this computer in the range box. |
| C | Subnet of class "C" will be scanned | Puts the class C subnet (x.x.x.1-254) of this computer in the range box. |
| Expand all | Expand all | Opens every device row. |
| Collapse all | Collapse all | Closes every device row. |

1. A separator stands after Pause and after C.
2. While a scan runs, IP and C are greyed.
3. The action toolbar (View > Show action toolbar) holds the actions of the right-click menu of a device. Its exact
   buttons are taken from the reference program before it is built (B14).
4. Lock toolbars keeps the toolbars where they are; without it they can be moved.

## B5. Range box and Search box

1. The range box takes IP addresses, ranges and lists, for example `192.0.2.1-100, 192.0.2.200`. While it is
   empty or not being edited, the right end shows in grey: "Example: 192.0.2.1-100, 192.0.2.200". The reference
   program's example uses a common home network range instead; ours uses the range set aside for documentation,
   because the push scan refuses home network addresses in the project.
2. The range box remembers the last ranges scanned for the next start. At the very first start it holds the subnet
   of this computer.
3. Enter in the range box starts the scan.
4. On the Favorites tab the range box is greyed and shows "Favorites list will be scanned": Scan then scans the
   favorites, and keeps the favorites list.
5. While a scan runs the range box and the tabs are greyed.
6. The Search box (with a magnifier icon, grey text "Search") shows only the devices whose text holds what is
   typed, as the person types.
7. Between the range box and the Search box stand the label "Profile:" and the Profile dropdown (our own addition),
   as narrow as the owner drew it, with room for "Network devices": what every device is asked (B10.3). It lists
   Default, then the other profiles by name, then All services, then "Edit profiles...", which
   opens Settings at Profiles. The list shows up to 16 rows before it scrolls (the owner, 4 December 2026). The choice is remembered and is used by Scan, Rescan, Scan from file and the
   favorites; it is greyed while a scan runs. A scan that can take longer than five minutes (every address alive,
   every port silent) first asks "This scan asks N ports on every device that answers, of M addresses, and can take
   up to about T. Scan anyway?" with Scan and Cancel.

## B6. The list of devices

1. Columns, as in the reference program: Status, Name, IP, Manufacturer, MAC address, Comments; and on request
   NetBIOS group, User and Date.
2. A right-click on the column header opens a menu with a tick for every column. Status is always shown (greyed in
   the menu). User and Date are greyed while their resource is not scanned (B10.3).
3. A click on a column header sorts by it; the IP column sorts by number. At the first start the list is sorted by
   IP.
4. Column widths and the shown columns are remembered. While View > Fit columns is ticked (our own addition, the
   owner, 3 December 2026), the shown columns together fill the list's width exactly, with no scroll bar sideways:
   each keeps its share when the window or the Details pane changes the list's width, a dragged column edge takes
   or gives the room from the next column (the last column's right edge is the list's edge and stays), a column shown or hidden gets or gives back its share, and the shares are
   remembered; the owner's first-start widths are the first shares. Unticked, each column has its own width.
4b. The list stands 12 pixels inside the frame of its tab page on all four sides, from frame line to frame line,
   scaled with the program (the owner, 3 December 2026).
4c. The cells of the list show no tooltips (the owner, 3 December 2026).
5. Status shows an icon: alive, dead or unknown. A device that does not answer is dead when the list knew it answering
   before or it is a favorite, also in a scan of the Results list (matched by IP address, the owner, 4 December 2026);
   otherwise it is unknown. Name is the device's name (DNS or NetBIOS); where none is found,
   the IP address, or the MAC address where that is the only name.
6. Manufacturer comes from the MAC address, through a list of manufacturers carried with the program.
7. A device row with more to show has an arrow; opened, it shows one row per service found (the services chosen in
   profile, B10.3 and B10.4) and one row per shared folder and printer. A
   service row reads the service's name and port, then what the server tells about itself where it tells something:
   "SMTP (25), ESMTP Postfix", "HTTP (80), Apache/2", "Home Assistant (8123)". The names of all services under a device
   start at the same position, with or without an icon. The row of a service with a
   conversation (a fingerprint, B10.6) reads the service type, the port, then the service's name when its conversation
   recognized it,
   then what the server tells about itself (the owner, 2 December 2026): "SMTP (25) Exim", "SMTPS (465) Exim",
   "HTTPS (443) Nextcloud, Apache". What the conversation's SHOW steps found follows the service's name (the owner,
   6 December 2026, Q228): "HTTPS (443) VMware ESXi 6.7.0 build-15160138". The type is the port's own type (465 is SMTPS); a port without one takes the
   service's type ("HTTPS (2222) DirectAdmin"); a conversation that asked for a web page (GET) reads
   HTTPS or HTTP the way the port was talked to, with the web icon and Tools. The row appears as soon as the port is
   found open; the service's name is added to that same row when the conversation succeeds. The services with a
   conversation on one port make one row (the owner, 5 December 2026): the ones that matched; when none matched, one
   row with "not recognized" after it, grey in the list and plain in exports and print: "HTTPS (443), not
   recognized". A service without a conversation has its own row: a person who ticks both SMTP and Exim gets two.
   For a service of a range of ports,
   each port that answered has its own row. A port asked on TCP and UDP that answers on both is one row. The Details
   pane and printing show the same services. A chosen row under a device is marked across the whole row, from the
   list's left edge, as a device row is (the owner, 3 December 2026).
8. A double-click on a device opens it as Explore does (B7).
9. The Favorites tab is a second list with the same columns and menus, holding the devices added to it; it is kept
   between starts.
10. A button in the header's corner, above the fold arrows, in a header cell of its own, with the icon of two
    triangles (one up, one down) and the tooltip "Expand/Collapse", as in Settings > Profiles, Services (the owner,
    2 December 2026). It is a sticky toggle (the owner, 4 December 2026), drawn pressed in while it is on, as the
    eye in Settings > Profiles, Services: on, every device is open, also a device that comes into the list later or
    gets its first rows later; off, every device is closed. A device folded by hand changes only that device. View >
    Expand all turns it on and Collapse all turns it off. It is remembered per list, off at the first start, and can
    be clicked with an empty list. The Status header starts right of it; the Status column is as much wider as the cell. The
    status icon stands centred under the word Status (the owner). The Results and the Favorites tab each have their
    own.

## B7. Right-click menus

**A device row (Results tab):** Explore (bold, the default) · Tools > · Copy > · Rescan · Save as... · Add to
favorites · Rename · Edit comment · Advanced >. Separators after Tools, after Save as and after Add to favorites.

1. Explore opens the device's shared folders in the file manager.
2. Tools >: Ping · Tracert · Telnet · SSH · HTTP · HTTPS · FTP · RDP · Wake-On-LAN.
   1. Ping and Tracert run in a terminal window (Tracert with `traceroute`; on Windows in a console window, with
      `ping -t` and `tracert`).
   2. Telnet, SSH, HTTP, HTTPS and FTP open the default app link (B10.5) of the device's service of that kind, or of
      the type's own service when the device has none. Without an app link: Telnet and SSH run in a terminal window,
      HTTP, HTTPS and FTP open the address in the desktop's own program for it (topic Q195).
   4. RDP opens a remote desktop session with the RDP program installed on the computer (on Windows its own
      Remote Desktop Connection).
   5. Wake-On-LAN sends the wake-up packet to the device's MAC address at once.
3. Copy >: All · Shared folders · Name · IP · NetBIOS group · Manufacturer · MAC address (separators after All and
   after Shared folders). Each puts that text on the clipboard.
4. Rescan scans this device again. Save as... saves the selected devices (B8).
5. Add to favorites adds the device to the Favorites tab. On the Favorites tab this item is Delete, which removes it
   from the favorites. As in the reference program, the selected devices on the Results tab can also be dragged onto
   the Favorites tab itself: dropping them there does what Add to favorites does (they are copied, a device already
   among the favorites is not added twice, the Results tab stays shown). While dragged, the rows are drawn 30% opaque,
   so the place to drop shows through. Anywhere else the pointer shows that they cannot be dropped.
6. Rename and Edit comment edit the Name or Comments cell in the list itself. A name or comment given this way is
   kept for that device between scans and starts.
7. Advanced >: Shut down... · Abort shut down.
   1. Shut down... opens the dialog box "Shutdown options": Use Windows authentication (ticked: the user name and
      password below are used; not ticked: they are greyed), User name, Password, Timeout (sec) (60), Message,
      Forced shutdown, Reboot; buttons Shutdown and Cancel. It shuts down or restarts a Windows computer through the
      Samba tools (on Windows through its own shutdown.exe, connected as the named user first).
   2. Abort shut down cancels a shutdown that is still counting down.
8. Every item of this menu can have keys (B10.7). A key does what the menu item would do at that moment, for the
   devices chosen in the list; where the item would not be in the menu, or greyed, the key does nothing (Add to
   favorites on the Results tab only, Delete on the Favorites tab only, Rescan not while a scan runs).

**A shared folder row:** Explore (bold) · Copy path · Properties. Copy path puts the share's address on the
clipboard; Properties shows the share's details.

**A service row:** first every app link (B10.5) that opens the service, its default bold and first, then the others
by name; a double-click on the row opens the default, with the values of this device and service (HTTP on 8080
opens `http://address:8080/`). Without an app link, for HTTP, HTTPS, FTP, SSH, Telnet and RDP the service itself
(bold, the default), which opens it as Tools does, at the port that answered. Then, on every service row, Copy
address, which puts the address and port on the clipboard (`192.0.2.10:5432`). Any other service has Copy address
only (topic Q195).

## B8. Files and printing

1. Save as... saves the list (or the selected devices) as HTML, XML or CSV, each with the services of every device
   (in CSV a last column, Services); the XML file and the kept favorites also keep whether each device's ports were
   asked (B3.4). The save window offers "Use comma as CSV delimiter".
2. Scan from file... reads ranges from a text file ("IP Scanner ranges (*.txt)") and scans them; it empties the
   Results list as Scan does.
3. Load favorites... reads favorites from an XML file ("Xml files (*.xml)"), files saved by earlier versions
   included.
4. Print preview... and Print... print the list as a table with the shown columns, each device followed by its
   services and shared folders, as the reference program prints it. The preview window is a window (Part A,
   section 2).

## B9. Status bar

1. It shows "N alive, N dead, N unknown".
2. While a scan runs it starts with the percentage ("28%, 60 alive, 0 dead, 0 unknown") and shows a progress bar
   over the rest of its width.
3. The right corner has the size grip.

## B10. Settings window

The chrono Settings window (Part A, section 5), opened by Settings > Options.... Enter never presses OK in it: a lot
is changed here, over a long time; no button is drawn as the one Enter presses. Esc closes it, and first asks
"Discard your changes?" when something was changed (the owner, 2 December 2026). Its sections, in this order:

1. **General** (Part A, section 5.1). The Language list holds 13 languages, each named in its own language and never
   translated. The language in use when Settings opens stands at the top, without a line below it, then the others
   in the order of their names: Dansk, Deutsch, English (United Kingdom), English (United States), Español, Français,
   Italiano, Nederlands, Norsk bokmål, Português (Portugal), Suomi, Svenska, 日本語; the list keeps that order while
   languages are tried (the owner, 5 December 2026, D-019; 4 December 2026, Q191). Every text of the program is in every language, and so are Qt's own texts the program shows (buttons,
   the file and print windows, key names): Qt's translation where Qt has the language, our own for Português
   (Portugal) and Norsk bokmål. A computer without a Japanese font uses the Noto Sans JP that comes with the program,
   for this program only; nothing is installed into the system. A language chosen in the list shows at once in every
   window, as the theme and the scaling do; the devices found, a running scan and what is chosen stay as they are. OK
   and Apply keep it; Cancel puts back the language shown before (the owner, 4 December 2026). Below the three Theme
   buttons: Alternating background color in tables. Last in the section, under the heading "Factory reset" (the
   owner's mockup, 4 December 2026, changelist BY): Delete All Settings, which, after the warning with Reset and
   Cancel, deletes every settings file and restarts the program as after a first install, the folder chrono-ip-scanner in
   Documents included (the owner, Q246; downloaded updates stay, Q247); the services and profiles
   come back from the program's file (B10.4, item 8) (application-requirements.md, section 12; changelist CO).
2. **Performance:** two framed groups (the owner, changelist CV). "Scanning": High-accuracy scanning (lower speed)
   (ticked at the first start), then Scanning speed, a slider from "Slow scanning, low CPU usage" to "Fast scanning,
   high CPU usage". Last in the section, "NetBIOS names charset": a dropdown, US English at the first start (the
   owner, changelist BX, Q193).
3. **Profiles, Services:** one section for the profiles and the services they tick (the owner, 2 December 2026).
   A profile is a set of ticks under a name: the Windows resources (Shared folders and printers, NetBIOS group,
   Active user name; Date, time, time zone) and the services of B10.4.
   1. Above the list the profile: the text "Profile:", the Profile dropdown, 200 pixels wide at 100% (the owner,
      2 December 2026; in the order of B5.7), and after it three square icon buttons as high as the dropdown, 6
      pixels apart (the owner's mockup, 3 December 2026): New (a plus; "New profile...": a profile with nothing
      ticked, under a new name; the owner, 3 December 2026), Rename (a pencil; "Rename profile...") and Delete (a red
      cross; "Delete profile", after a question); Rename and Delete greyed on Default;
      the section opens with the profile last shown there, whether Settings closed with OK or Cancel; when that one
      is gone, with the main window's (the owner, 3 December 2026);
      in the upper right corner the (i) of 13. below and three dots, as large as each other, round: under the mouse a
      round backdrop a shade off the background (darker on light, lighter on dark), the "i" and the dots in its
      middle; while the pane is open an outline of a circle round the (i). The three dots hold Save profile...,
      Load profile..., a line, Import services..., Export services.... Then one list of ticks: the group Windows resources
      first, then the groups of B10.4 with their services, then the rows outside any group, without a group
      row. A group's tick is ticked, empty, or "–" when some of its services are; a click on a group's name only
      chooses it, its arrow and the Left and Right keys open and close it (the owner, 2 December 2026). The Windows
      resources are no services, but their rows act exactly like every other row (the owner, 2 December 2026): they
      are ticked, chosen, deleted (Ctrl+A and Delete empty the whole list), renamed with Edit, moved to another group,
      dragged, sorted, exported, imported and restored like any row, and their group like any group. They are kept
      in the list and in `data/services.json` (in the group Windows resources); a deleted one is not asked by a scan. The tick boxes are clearly visible in the light and the dark theme, whatever
      colours the desktop has.
      1. The list has columns under headers, as a mail program's list: Name (with the tick box), Ports (each
         line's ports, joined by ", "), Protocol (TCP, UDP or TCP+UDP; each line's when they differ), Service
         type and Conversation. The Windows resources leave the last four empty. Conversation, last, is as narrow
         as the eye's cell, its header the owner's chat icon with the tooltip "Conversation"; a service whose
         conversation is active (its Fingerprint ticked, on TCP) shows the chat icon there, any other row nothing
         (the owner, 3 December 2026, Q98). Sorted by it, the services with a conversation come first. A group is one row across the whole list, in
         bold on a grey band, in both themes.
      2. A click on a header sorts the services inside each group by that column, a second click the other way;
         Ports sorts by the first port number; equal values by name, A to Z either way. The groups keep their
         order both ways. Each time Settings opens, the
         list is sorted by Name, A to Z.
      3. The columns start at the shares the owner measured in his own list (2 December 2026): Name 51.2%, Ports
         15.8%, Protocol 12.8%, Service type 20.3% of the list's width less the Conversation column. The columns always fill the list exactly, never with a horizontal scroll bar: dragging an
         edge changes the column left of it, and the columns right of it give or take the difference, the nearest
         first, none narrower than its header. Each column has a share of the list's width, together 100%: only
         the first fit and a drag of an edge set the shares, and a drag's shares are kept in the settings file
         (Delete All Settings removes them). A wider or narrower window, maximizing, restoring and another scale
         keep every column's share. A value that is cut off ends in "..." and shows whole when the pointer rests
         on it.
      4. Search looks in every column: "3306" finds MySQL.
      5. A button in the header's corner, above the fold arrows, in a header cell of its own, with the owner's icon
         (two plain triangles, one up, one down) and the tooltip "Expand/Collapse": when a group shown is closed
         it opens every group shown, else it closes them; while a search is typed in, only the groups shown.
      6. Each group opens as the person left it, kept in the settings file; the first time, and for a new group,
         open. A search opens the groups with matches only while it lasts.
      7. A click chooses the whole row. A double-click on a service's Name, Ports, Protocol or Service type cell
         (not on its tick box or left of it) opens the service's window (B10.4.1), a Windows resource's its name;
         a group does nothing.
      8. Hide unused: a button right of Expand/Collapse, in a header cell of its own, with the owner's eye icon and
         the tooltip "Hide unused". Pushed in, its cell is drawn pressed in and every service and Windows resource
         without a tick is hidden, and every group left without a row; a second click shows everything again.
         Search works together with it. A tick taken off while it is pushed in keeps its row until the list is
         shown again (the button, another profile, a search). It stays pushed in for every profile and is kept in
         the settings file; the first time it is out.
      9. Below the list the services: New with a menu Service... and Group..., Edit... and
         Delete, for what is chosen, then the Search field to the right edge; more
         room between these and Restore Defaults, OK and Cancel. A new service goes into the group of what is
         chosen.
      10. Several rows are chosen with the mouse and the keyboard (Ctrl and Shift), as in a file manager. Edit...
          is greyed then; Delete asks once for all of them, a chosen group with all its rows; Export services... writes only the chosen services
          when more than one is chosen. Dragging chosen services onto a group, or the right-click menu's "Move to
          group", moves them there; the dragged picture is 30% opaque so the group under it stays visible. The
          right-click menu also has New, Edit and Delete, and Select and Deselect, which tick or untick every chosen
          row, the Windows resources too; a chosen group stands for all its rows (the owner, 2 December 2026).
      11. Keys in the list: Ctrl+N a new service; Ctrl+Shift+N and Ctrl+G a new group; Enter edits (a group: its
          name); Delete deletes after asking; Space with two or more chosen rows ticks them all when one of them is
          not ticked, and else unticks them all, the Windows resources too and a chosen group's rows (the owner,
          2 December 2026); Space on one row ticks or unticks it (a group: as 2. below).
      12. Search also finds every service whose ports or ranges hold a typed number: "8880" finds 8876-8889. What
          it shows is always services.
      13. An (i) button in the upper right corner opens and closes a pane right of the list, on a handle that drags
          it wider or narrower (8 pixels wide to the mouse at all times, drawn only as five dots in its middle) and closes it when
          dragged past its least width. Closed, the pane leaves the list to the Search field's right edge; right of
          the list, in the window's margin, a strip with a narrow tab in its middle opens it when the tab is clicked, a
          small triangle pointing right. While the pane is open the strip stays, right of the pane in the same margin,
          its triangle pointing left, and a click closes the pane. It is clicked only, never dragged: so close to the
          window's edge a drag was taken for the edge's (the owner, changelist CY). The key of View > Show the Details
          pane, Ctrl+B unless changed in Settings > Keyboard shortcuts, opens and closes it too, anywhere on this
          page (the owner, changelist DB). It starts closed, fairly narrow; open
          or closed and its width are kept in the settings file. It only shows, never changes: for a service its
          name in bold with its group, every port line with its protocol, its type with one line on what it does,
          and "In profiles:", each profile a link that shows that profile with the service still chosen; for a
          group its name and how many of its services the profile ticks; for several rows how many; for none a
          grey "Choose a service to see its details."
      13a. The pane opens outward (the owner, changelist CX; D-024), here and in the main window (B3, item 4a):
          opening it makes the window wider to the right by the pane and its handle, and closing it makes the window
          narrower by them again; the list keeps its width. Without room to the right the window first moves left,
          as far as the screen's left edge; only what still does not fit is taken from the list, as is all of it in a
          maximized window. Closing never moves the window back. The divider keeps the window's width: the list and
          the pane share it. Dragging the window wider or narrower changes only the pane, within its least width and
          at most half the list's width without the pane; with the pane closed the list takes it. The window's size
          is kept without the pane, the pane's width beside it. In Settings, arriving on Profiles, Services with the
          pane open widens the window and leaving it narrows it again; with the pane closed nothing changes.
   2. A click on a group's "–" box (or Space on it) ticks all its services, the next click none, the next gives
      back the ticks it had, and round again, until something else is clicked; a group that was ticked or empty
      only goes between ticked and empty.
   3. Save profile... writes the profile shown, the services it ticks and their groups to a JSON file, proposed as
      the profile's name, in the format of Export... (B10.4). Load profile... reads such a file (an Export... file
      too): its services and groups that are missing are added to Services (as Import... with Add), then its
      profiles; a profile of the same name is replaced only after "A profile named ... already exists. Replace
      it?" with Replace and Cancel. All services is loaded like any profile. A file that cannot be read loads nothing and says
      why. It counts after OK, as everything here.
   4. Default is always there: it can be changed, not renamed or deleted. The program's file ticks in it the
      reference program's resources: Shared folders and printers, NetBIOS group, HTTP, HTTPS, FTP.
   5. All services is a profile like the others that starts with every service and every Windows resource ticked (the owner, 2 December 2026):
      its ticks can be changed, it can be renamed and deleted, and a service added later is not ticked in it by
      itself. It keeps its place, last in the lists.
   6. Suggested, to change or delete: Web, Email, Remote access, Windows, Printers, Network devices, Quick (nothing
      but the alive check, the names and the MAC address).
   7. A service deleted in B10.4 leaves every profile.
   8. The profiles, like the services, come from the program's file `data/services.json` (B10.4, item 8).
4. **The services:** every service the profiles can tick, one list the person may change entirely, in Profiles,
   Services (B10.3); the services of the program's file only start out in it.
   1. New service, Edit... and a double-click open the service's window, top to bottom (the owner, 2 December
      2026): Group ("(No group)" or a group; a new service gets the group of the chosen row), Name (the cursor
      starts here), the Service type, one or more lines of ports (`22, 25, 8876-8889`: 1 to 65535, a range from low
      to high, no empty part), each with its protocol (TCP, UDP or TCP+UDP), [+] for another line and [×] to
      remove one (small square buttons with a frame), and, right of these fields and as high as they are, "Used in
      these profiles:", every profile with a tick (the list scrolls when there are more than fit) (All services
      too; a new service starts in no profile). Below Ports, "Application:": a dropdown of only the app links that
      open this service (B10.5), its default chosen; choosing another makes that one its default; with no app link
      it shows "No application" and has nothing to choose (the owner's mockup, 4 December 2026, Q207, Q208). Below them, over the whole width, the checkbox "Fingerprint" on a
      line of its own (the owner, 3 December 2026, Q96), with "1 step" or "3 steps" in grey right of it when the service
      has a conversation. Ticked, the conversation (B10.6) shows in a frame right below it and runs in a scan; not
      ticked, it is folded away and does not run, its steps kept; a service is asked as a plain service of its type
      then. A plain service starts unticked. The window opens with the conversation showing when it is ticked. A
      conversation without steps shows one empty step: "Choose…" in grey in its command box (the list holds only the
      seven commands), its field and buttons greyed until a command is picked; [×] on the last step gives that empty
      step back (the owner, 3 December 2026, Q101). While Fingerprint is ticked on TCP and no step is ACCEPT or
      REJECT, "The conversation needs at least one ACCEPT or REJECT." stands in red, a size smaller, in the room
      between the frame and OK, on the frame's left edge, and OK is greyed; the conversation's other messages (a WAIT
      outside 1 to 60, a GET without "/") stand there too. It takes no room of its own: no height changes when it
      comes or goes (the owner's mockup). The conversation fills the whole width and keeps its
      content's height, up to 8 steps; from 9 steps on the steps scroll, the area as high as 8 steps, and a new
      step or the step Tab reaches is scrolled into view (the owner, 3 December 2026). [+] and [×] make the window
      a row taller or shorter while it has 8 steps or fewer, the room below the frame kept; when the window is made
      taller, the room goes below it, above OK and Cancel; closed, the window
      is as high as its content and changes only in width. The window opens 640 wide at 100%, as high as its content;
      more width goes to the fields, the profiles keep their width; the help text above the steps wraps at the frame's
      edge; a step's fields are as high as its buttons. Spacing as the standard: 12 around and between the parts (16
      above the Fingerprint line and 8 below it), 18 between the columns, 6 between rows. When every line of ports is
      UDP the checkbox is greyed with its state kept, "A conversation requires TCP" in grey beside it, the conversation
      folded and not run; a TCP line brings it back (the owner, 3 December 2026). Tab and Shift+Tab follow that
      order. Choosing a
      Service type fills its usual port while
      the lines are empty or hold only what the program filled in; ports the person typed are never replaced. OK stays greyed until the service is right; a wrong port shows a short hint. Cancel leaves the
      service as it was.
   2. Delete asks first, and says in how many profiles the service is ticked.
   3. New > Group... asks the name of a new group; Edit... on a group renames it. A group that still holds services
      is not deleted: "The group ... still holds N services. Move or delete them first."; an empty one is deleted
      after asking.
   4. The Service type is the language the service speaks, which decides how it is asked, on whatever port it
      stands: Generic (only whether something answers; on UDP an empty datagram, shown only when it answers), HTTP,
      HTTPS (the server's name), SMTP, Submission, POP3, IMAP, SSH, FTP (the server's greeting), SMTPS, POP3S, IMAPS,
      Telnet, RDP, VNC, FTPS, and DNS, NTP, SNMP, mDNS, UPnP (a real question on UDP); no fingerprints: a
      fingerprint is a service with a conversation (B10.6). Typing a usual port proposes
      its type (25 gives SMTP) and its protocol, until the person picks a type. HTTP, HTTPS, FTP, SSH, Telnet and RDP
      open as Tools does, at the port that answered.
   5. Export services... writes the services, the groups and the profiles to a JSON file, proposed as
      `chrono-ip-scanner-services.json`: `{"program": "Chrono IP Scanner", "format": 3, "groups", "services",
      "resources", "profiles"}`, each service with its conversation; Save profile... writes them too. Import
      services... adds only what the list does not have yet and overwrites nothing (the owner, 2 December 2026): a
      group of the same key or name and a service of the same key (else of the same name in the same group) stay as
      they are; a profile of the same key or name keeps its ticks and gets the file's ticks it does not have, so
      deleted services come back ticked (the owner, 2 December 2026). Only files of format 3 are read; a file that cannot be read,
      or is not such a file, changes nothing and says why.
   6. Restore Defaults reads the program's services file again: its groups, services and profiles overwrite the ones
      that are the same; the person's others stay. Everything here counts after OK; Cancel takes it back.
   7. Only alive devices are asked, as many ports at the same time as the Scanning speed (B10.2) leaves room for.
   8. The program's own files (the owner, 2 December 2026; D-015): `data/services.json` (the groups, the services
      with their conversations, the Windows resources and the profiles, in the format of Export services...), beside
      the program, in the package at `/opt/chrono-ip-scanner/data/`. Nothing of them is in the code. They are imported
      once, at the first start, when the settings file holds no services; again only by the person's action
      (Restore Defaults, Import..., or Delete All Settings, after which the next read is a first start). A person who
      deleted a service gets it back by importing the same file. A new version of these files needs
      no new code and keeps the version number; an earlier settings file is not changed by it. Without the files
      the program starts with what it could read (without the services file: an empty Default) and keeps nothing,
      so the next start reads them again. No settings or files of older versions are read. The first start also
      copies the file to the folder `chrono-ip-scanner` in the person's Documents folder (whatever the desktop
      calls it), where a person looks. Every later start renews that copy when the program's file changed, unless the
      person changed the copy; a copy from before 1.3.120, which the program cannot tell apart, is kept beside it as
      `services.json.old` (the owner, 6 December 2026). A copy the person removed is not brought back. Import services... opens in that
      folder (the owner, 2 December 2026).
5. **Apps**, last in the sidebar, after Keyboard shortcuts. It replaces Misc, whose other settings moved to General
   and Performance (the owner, 4 December 2026, changelist BX, Q192). It holds the app links (the owner, 4 December
   2026, topic Q195, changelist BZ, D-020): each opens the services it ticks with a program, or with the operating
   system's associated application.
   1. One card per app link, in the order of their names: its name, the services it opens (a whole service type as
      "HTTPS (all)") with a star on each it is the default for, and its command line ("The operating system's
      associated application" for those). A ⋮ button in the card's top right corner, drawn on a circle as the ⋮
      above Profiles, Services, opens a menu right-aligned under it: Edit, "Make default for"
      (the services of the card that other cards also open, a check mark where it is the default; not shown when
      there are none) and Delete (asked first). A double-click anywhere on a card opens its Edit window, as Edit does.
      [Add application] stands below the last card. Restore Defaults puts
      back the four ready-made links.
   2. The four ready-made links, made at the first start of 1.3.114, do what the program did before: SSH (`ssh -p
      {port} {ip}` in a terminal), Telnet (`telnet {ip} {port}` in a terminal), FTP and Web browser (HTTP and HTTPS),
      both with the operating system's associated application. A program chosen in an old field of Apps carries over
      into its link, given `{ip}`, or `{url}` for FTP and the web.
   3. The window "Add application" or "Edit application": Name; "This program" or "The operating system's associated
      application", the latter shown only while every service ticked is HTTP, HTTPS or FTP, never greyed (Q202);
      Program with "..."; Options; a button per value that puts it at the cursor: {ip}, {name}, {mac},
      {manufacturer}, {workgroup}, {user}, {port}, {service}, {url} (braces, Q194); Example, the command line with
      made-up values, as it is typed; Run in a terminal; right of these, "Opens these services:", the named services
      under their service types, each type with a tick of its own that ticks all of it (half-ticked when only some
      are). A type ticked whole also opens the services of that type added later. OK waits for a name, and for a
      program unless the associated application is chosen.
   4. Every service has one default app link, never two: the one chosen (in "Make default for" or in "Application:"
      of the service's window), else the first by name that opens it. The values are those of the device and the
      service opened; a value not known is empty; a value with a space stays one argument.
6. **Fingerprints** (the owner, 2 December 2026; D-014, D-016): a fingerprint tells one program apart from every other by
   a conversation with the port, which must succeed from its first step to its last.
   1. The steps, one per line, each a command and its text: SEND (sends the text as one line; the line ending is
      added), GET (asks for a web page, "/status.php"; the program adds the address, the port and the rest of the
      request), POST (sends a body to a web page: the page, a space, then the body, "/sdk <?xml ..."; the program adds
      the address, the port, the body's length and the rest of the request), ACCEPT (the last reply must contain the
      text; an empty text: the server must have said something), REJECT (the last reply must not contain the text),
      SHOW (the value in the last reply right after the text, up to the next "<", double quote, comma or the end of
      the line, without
      spaces at its ends, is shown after the service's name; when the text is not in the reply nothing is shown and
      the conversation goes on; the owner, 6 December 2026, Q227), AND and OR (no text), WAIT (a number of seconds, 1
      to 60, before the next step).
   2. The ACCEPT and REJECT lines after a reply are its inspection block. An AND or OR line starts a new group in
      it; in an AND group every check must succeed, in an OR group one; every group must succeed. The block starts
      as AND; SEND, GET and POST end it, so the next block starts as AND again. A SHOW line reads the same reply. WAIT ends nothing: the checks after it read
      the reply with what arrived during the wait. Upper and lower case do not count.
   3. A conversation is held only on a TCP port that answered; a UDP line of the service is asked as its Service
      type says. The port is talked to encrypted (HTTPS, TLS) when it
      answers that way, else plain, whatever its number; any certificate is accepted; a redirect is not followed
      (the port it points to is asked itself). Each step waits at most as long as the scan waits for a service; the
      first step that fails ends the conversation: not this program. The port's row appears as soon as the port is
      found open; the service's name is added to it when the conversation succeeds (B6.7).
   4. A conversation needs at least one ACCEPT or REJECT (a SHOW is no check); a GET's page starts with "/"; a
      POST's page starts with "/" and has a body after a space; a SHOW has a text.
   5. A fingerprint is a service with a conversation (the owner, 3 December 2026; D-016): no separate list, section,
      window or file. The service's own Service type is the language its conversation speaks (SMTP for Exim, HTTPS
      for Nextcloud), its own ports are where it is asked, and its name shows after the port when it is recognized.
      Its conversation is edited in the service window (B10.4.1), shown in the info pane, and kept, exported,
      imported, restored and deleted with the service. A conversation without steps is none; its window shows the
      empty "Choose…" step (B10.4.1); a step with a command picked counts, also when its text is empty. It can be
      switched off without losing its steps ("fingerprint": false in files; on when a file does not say); the info
      pane then reads "Fingerprint (off)" (the owner, 3 December 2026).
   6. The program's file `data/services.json` (B10.4, item 8) holds 21 services with a conversation: Cockpit,
      cPanel, DirectAdmin, Emby, Exim (SMTP on 25, 465, 587), Grafana, Home Assistant, Immich, Jellyfin, Nextcloud,
      Node-RED, ownCloud, Plex, Plesk, Portainer, Proxmox VE, Synology DSM, UniFi Network, VMware ESXi (any version,
      shown with its version and build: a POST of the vSphere API's RetrieveServiceContent to /sdk), Webmin and WHM, in Control
      Panels, Home Servers and (Exim) Email. None is in the code.
7. **Keyboard shortcuts** (the owner, 5 December 2026; D-018), as in Chrono Viewer and Chrono Vault, also opened by
   Help > Keyboard shortcuts...:
   1. Every action of the program can have keys: every item of the menus, the toolbar's Scan, Pause, IP and C, and
      every item of a device row's right-click menu, Tools, Copy and Advanced included. One action may have several
      keys; its menu item shows the first.
   2. The rows stand under the headings File, View, Settings, Help, Toolbar and Right-click menu, with Tools, Copy
      and Advanced under Right-click menu. A row shows the words of its menu item, each key on a line of its own
      with a x button that takes that key away, and one + button that adds a key: key, x, +, with 24 pixels at 100%
      before the x and 6 between x and + (the owner, changelist CT). An action without keys shows "no key" in grey.
   3. + opens a box that takes the next key pressed. Escape cancels it and is never taken; so does its Cancel button.
   4. A key belongs to one action only. A key another action has is asked first: "This key has already been
      assigned", naming both actions with their heading ("Right-click menu > Copy > IP"). OK takes that one key
      from the other action, which keeps its other keys; Cancel changes nothing.
   5. The keys of the menus at the first start are the ones of B3; every other action has none. Restore Defaults
      puts them back. As in every section, nothing changes before OK or Apply.

## B11. Left out

What only serves the reference program's maker is not built (the owner, Q8): its remote-control product (the
toolbar, the menu, the right-click submenu, the install items in Help, and its port settings under Resources), the
web links in Help (report a bug, request a feature, community), the maker's Check for updates in Help and its
setting under Misc, Help > Contents, and the Language submenu (the language is in Settings > General). Our own
update is that of Part A section 11: the automatic check set in Settings > General, and the "Check for update" button
of the About box (B12).

## B12. About box

The About box of Part A, section 10, opened by Help > About... and F1. It is a window: Chrono IP Scanner's name and
version, the copyright of Rob Vandenberg, the link `https://github.com/rob-vandenberg/chrono-ip-scanner`, the full
AGPL-3.0 licence text in a scrolling box, and the buttons "Check for update" and "Close". Check for update finds,
downloads and installs an update as Part A section 11 says, and shows its other answers in the box itself (11.8).

## B13. Single instance, windows and dialog boxes

Part A applies: one running instance; the main window, the Settings window, the About box and the print preview are
windows and remember their size and place; Shutdown options and every message are dialog boxes.

## B14. Still to be taken from the reference program

What the screenshots do not show is looked up in the reference program before that part is built: the buttons of
the action toolbar, the Details pane and the Properties of a shared folder.
