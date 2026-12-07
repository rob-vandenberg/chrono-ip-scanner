# Chrono IP Scanner

Chrono IP Scanner finds the devices on your network: computers, printers, phones, media players, routers, servers.
For each device it shows its name, IP address, manufacturer and MAC address, and the services, shared folders and
printers it offers. It recognizes the programs behind the ports, such as Nextcloud, Home Assistant, Proxmox VE or a
VMware ESXi host with its version. From the list you open what it found, wake a computer up or shut it down.

It runs on Linux and Windows, in a dark or a light theme, in 13 languages, and scales from 50% to 200%.

![The main window after a scan (dark theme)](images/readme/main-window-dark.png)

*The main window after a scan, dark theme. All devices in these pictures are made up.*

![The main window after a scan (light theme)](images/readme/main-window-light.png)

*The same window in the light theme.*

![Devices opened, with the Details pane (dark theme)](images/readme/details-dark.png)

*Devices opened to show what they offer, with the Details pane on the right.*

## What it does

1. **Scans any range:** single addresses, ranges and lists, such as `192.0.2.1-100, 192.0.2.200`. The IP button
   fills in the subnet of your computer, the C button its class C subnet. The Profile box beside the range box
   chooses what each device is asked. Enter starts the scan; Pause and Stop work while it runs.
2. **Shows every device:** alive, dead (it answered before and does not now) or unknown, with its name (DNS or
   NetBIOS), IP address, manufacturer (from the MAC address, through a list carried with the program), MAC address
   and your own comment. NetBIOS group, active user and date can be shown too.
3. **Shows what a device offers:** every service of the chosen profile that answers, such as HTTP, HTTPS, FTP, SSH,
   SMTP or RDP, each with its port and what the server says about itself ("HTTP (80), nginx"), and its shared
   folders and printers. A double-click opens the shared folders in your file manager, or the service itself.
4. **Recognizes programs by their fingerprint:** a short conversation with the port tells one program apart from
   every other web or mail server. The service then reads "HTTPS (443) Nextcloud", "SMTP (25) Exim" or
   "HTTPS (443) VMware ESXi 8.0.3 build-24022510". A port that answers but does not match reads
   "..., not recognized". See [Fingerprints](#fingerprints).
5. **Filters the list:** the View menu shows or hides alive, dead and unknown devices, and narrows the alive ones
   down in layers: Only listening (devices with an open port), and under it Only recognized (only the services a
   fingerprint recognized) or Only unrecognized; Only silent shows the devices that were asked and answered on no
   port. Search filters as you type.
6. **Tools for each device:** Ping, Tracert, Telnet, SSH, HTTP, HTTPS, FTP, RDP and Wake-On-LAN; copy its name,
   address or shared folders; rename it or give it a comment, kept between scans. A service opens with the app you
   chose for it (see [Apps](#apps)).
7. **Shut down or restart** a Windows computer, with a time-out and a message, and cancel a shutdown that is still
   counting down.
8. **Favorites:** a second list of the devices you keep an eye on, kept between starts. Add devices from the menu or
   drag them onto the Favorites tab. Scan only the favorites with one click.
9. **Save and print:** save the list or the chosen devices as HTML, XML or CSV, print it or see a print preview; scan
   the ranges in a text file; load favorites from an XML file.
10. **Updates itself:** it finds a newer version on GitHub, downloads it, checks it against GitHub's SHA-256
    fingerprint and installs it, after you agree.

![View > Only recognized (dark theme)](images/readme/only-recognized-dark.png)

*View > Only recognized: only the services a fingerprint recognized, with VMware ESXi's version.*

## Settings

Settings > Options... has five sections:

1. **General:** the language (the one in use at the top, then the 12 others by name; a language chosen shows at
   once), the theme (Light, Dark or Follow the system), alternate row colours, UI scaling from 50% to 200%, how
   often to check for updates (Daily, Weekly, Monthly or Never), and, under Factory reset, Delete stored data.
2. **Performance:** high-accuracy scanning, the scanning speed, and the character set of NetBIOS names.
3. **Profiles, Services:** what to look for on each device. See [Profiles and services](#profiles-and-services).
4. **Keyboard shortcuts:** one or more keys for every command of the menus, the toolbar and the right-click menu.
   A key belongs to one command only; a key already in use is asked about first.
5. **Apps:** the programs that open the services found. See [Apps](#apps).

![Settings, General (light theme)](images/readme/settings-light.png)

*Settings > General, light theme.*

### Profiles and services

A **profile** is a named set of ticks: what a scan asks every device. It can tick the Windows resources (shared
folders and printers, NetBIOS group, active user, date and time) and any of the services. The program starts with
nine profiles: Default, All services, and suggestions to start from (Web, Email, Remote access, Windows, Printers,
Network devices and Quick, which only finds the devices, their names and MAC addresses). The buttons beside the
Profile box make, rename and delete profiles.

Below the profile comes one list of every **service**, in groups: 58 to start with (37 common services and 21
fingerprints), in Web, Email, Remote access, File transfer, Name and time, Printing, Directory, Databases, Network
devices, Control Panels and Home Servers, and any of your own.

1. **Columns:** Name with its tick, Ports (`22, 25, 8876-8889`), Protocol (TCP, UDP or TCP+UDP), Service type, and
   a chat icon for a service with a fingerprint. A click on a header sorts within each group; the columns always fill
   the list and keep their widths.
2. **Ticks:** a group's tick ticks all its services, none, or back to what it had. Several rows are chosen as in a
   file manager; Space ticks or unticks them all.
3. **Finding a service:** Search looks in every column, and finds the port in a range ("8880" finds 8876-8889).
   Expand/Collapse opens or closes every group; the eye button hides every row without a tick.
4. **Changing the list:** New makes a service or a group, Edit... (or a double-click) opens a service, Delete
   removes it after saying in how many profiles it is ticked. Drag services onto another group, or use the
   right-click menu's Move to group.
5. **The details pane:** the (i) button opens a pane beside the list with everything about the chosen row: its
   ports, its type, its fingerprint, and the profiles that tick it, each a link that shows that profile.
6. **Files:** the three dots save and load a single profile, and export and import all services, groups and
   profiles as one JSON file. Import adds what is missing and overwrites nothing. Restore Defaults reads the
   program's own list again.

![Settings, Profiles, Services, with the details pane open (dark theme)](images/readme/profiles-services-dark.png)

*Settings > Profiles, Services, dark theme, with the details pane open.*

A **service's window** holds its group, name, service type, one or more lines of ports with their protocol, the app
that opens it, and the profiles that tick it. The **service type** is the language the service speaks, which
decides how it is asked on whatever port it stands: Generic, HTTP, HTTPS, SMTP, Submission, POP3, IMAP, SSH, FTP,
SMTPS, POP3S, IMAPS, Telnet, RDP, VNC, FTPS, DNS, NTP, SNMP, mDNS or UPnP. Typing a usual port proposes its type
(25 gives SMTP).

### Fingerprints

A fingerprint is a service with a **conversation**: a few steps that must all succeed, from the first to the last.
Tick **Fingerprint** in the service's window and the steps appear below it:

| Step | What it does |
|---|---|
| SEND | Sends a line of text. |
| GET | Asks for a web page, such as `/status.php`. |
| POST | Sends a body to a web page: the page, a space, then the body. |
| ACCEPT | The last reply must contain the text. |
| REJECT | The last reply must not contain the text. |
| SHOW | Shows the value right after the text in the last reply after the service's name, such as a version. |
| AND, OR | Group the ACCEPT and REJECT checks: all of an AND group must succeed, one of an OR group. |
| WAIT | Waits 1 to 60 seconds before the next step. |

The conversation runs on every TCP port of the service that answers, encrypted or plain as the port answers. When
it succeeds, the device shows the service's name after the port, and what SHOW found after that. Untick Fingerprint
to switch the conversation off without losing its steps.

![The service window of VMware ESXi, with its fingerprint (dark theme)](images/readme/service-fingerprint-dark.png)

*The service window of VMware ESXi: a POST to the vSphere API, an ACCEPT, and a SHOW that reads the version.*

The program comes with 21 fingerprints: Cockpit, cPanel, DirectAdmin, Emby, Exim, Grafana, Home Assistant, Immich,
Jellyfin, Nextcloud, Node-RED, ownCloud, Plex, Plesk, Portainer, Proxmox VE, Synology DSM, UniFi Network,
VMware ESXi, Webmin and WHM.

**The program's own file:** the services, their fingerprints, the groups and the profiles live in
`data/services.json`, not in the code. The program reads it at its first start, and again when you choose Restore
Defaults or import it. The first start also copies it to the folder `chrono-ip-scanner` in your Documents folder,
where a later version renews it unless you changed your copy. Settings > Profiles, Services > Import services...
opens in that folder.

### Apps

Settings > Apps holds the **app links**: which program opens which services. Each link is a card with its name, the
services it opens, and its command line. A link opens its services with a program of your choice, or with your
operating system's own program for HTTP, HTTPS and FTP.

1. **Add application** makes a link: a name, the program and its options, and the services it opens. A service type
   ticked whole ("HTTPS (all)") also opens the services of that type you add later.
2. **Values** in the options are filled in from the device and the service opened: `{ip}`, `{name}`, `{mac}`,
   `{manufacturer}`, `{workgroup}`, `{user}`, `{port}`, `{service}` and `{url}`. An example shows the command line
   as it will run. A link can run in a terminal.
3. **One default per service:** every service has one link that opens it, marked with a star. The ⋮ menu of a card
   makes it the default for a service, edits it or deletes it; a service's own window chooses its default as well.
4. **Ready-made links:** SSH (`ssh -p {port} {ip}` in a terminal), Telnet (`telnet {ip} {port}` in a terminal), FTP
   and Web browser (HTTP and HTTPS, with your operating system's own program). Restore Defaults puts them back.

![Settings, Apps (light theme)](images/readme/apps-light.png)

*Settings > Apps, light theme, with the four ready-made links.*

## Installing

Download the package for your system from the
[releases page](https://github.com/rob-vandenberg/chrono-ip-scanner/releases):

| System | Package |
|---|---|
| Debian, Ubuntu, Linux Mint and others | `chrono-ip-scanner-<version>-amd64.deb` |
| Fedora, openSUSE and others | `chrono-ip-scanner-<version>-x86_64.rpm` |
| Windows | `chrono-ip-scanner-<version>-setup.exe` |

On Linux, open the package with your software installer, or install it from a terminal, for example:

```bash
sudo apt install ./chrono-ip-scanner-1.4.126-amd64.deb
```

On Windows, run the setup.

The package brings everything the program itself needs. On Linux, for some of its tools it uses programs of your
system, which the package installs as well: the Samba client tools (shared folders, date, shut down), `traceroute`
and `ping`. Telnet, SSH and the other services open with the apps of Settings > Apps.

The scan needs no administrator rights.

## Updates

Chrono IP Scanner looks for a newer version on GitHub by itself, as often as Settings > General says (daily at
first), and whenever you click **Check for update** in the About box (Help > About..., or F1).

![An update is available (light theme)](images/readme/update-available-light.png)

*An update is offered.*

1. **Download** saves the new package in your Downloads folder, shows its progress and can be stopped. The file is
   checked against GitHub's SHA-256 fingerprint; a file that does not match is thrown away.
2. **Install** hands the package to your system's software installer, which asks for your password.
3. **Restart** closes the program and starts the new version. **Close** closes only the window; the new version
   runs the next time you start the program.
4. **Skip this update** stops the automatic check from offering this version again.

The requests to GitHub carry only the program's name and version. A copy that was not installed from a package
cannot update itself, and says so.

![The About box (dark theme)](images/readme/about-dark.png)

*The About box, dark theme.*

## Building from source

You need a C++20 compiler, CMake 3.21 or newer and Qt 6.8 or newer (Core, Concurrent, DBus, Gui, Network,
PrintSupport, Svg, Widgets, Test and LinguistTools).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
cd build && ctest
```

The program is `build/src/app/chrono-ip-scanner`.

## Licence

Copyright © 2026 Rob Vandenberg.

Chrono IP Scanner is free software under the
[GNU Affero General Public License, version 3](LICENSE). It includes the Noto fonts, under the SIL Open Font
License.
