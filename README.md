# Chrono IP Scanner

Chrono IP Scanner finds the devices on your network: computers, printers, phones, media players, routers. For each
device it shows its name, IP address, manufacturer and MAC address, and the web pages, FTP servers, remote desktops,
shared folders and printers it offers. From the list you open them, wake a computer up or shut it down.

It runs on Linux, in a dark or a light theme, and scales from 50% to 200%.

![The main window after a scan (dark theme)](images/readme/main-window-dark.png)

*The main window after a scan, dark theme. All devices in these pictures are made up.*

![The main window after a scan (light theme)](images/readme/main-window-light.png)

*The same window in the light theme.*

![A device opened, with the Details pane (dark theme)](images/readme/details-dark.png)

*Devices opened to show what they offer, with the Details pane on the right.*

## What it does

1. **Scans any range:** single addresses, ranges and lists, such as `192.0.2.1-100, 192.0.2.200`. The IP button
   fills in the subnet of your computer, the C button its class C subnet. The Profile box beside the range box
   chooses what each device is asked. Enter starts the scan; Pause and Stop work while it runs.
2. **Shows every device:** alive, dead (it answered before and does not now) or unknown, with its name (DNS or
   NetBIOS), IP address, manufacturer (from the MAC address, through a list carried with the program), MAC address
   and your own comment. NetBIOS group, active user and date can be shown too.
3. **Shows what a device offers:** every service of the chosen profile that answers, such as HTTP, HTTPS, FTP, SSH,
   SMTP or RDP, each with its port and what the server says about itself ("SMTP (25), ESMTP Postfix"), and its shared
   folders and printers. A double-click opens the shared folders in your file manager, or the service itself.
4. **Tools for each device:** Ping, Tracert, Telnet, SSH, HTTP, HTTPS, FTP, RDP and Wake-On-LAN; copy its name,
   address or shared folders; rename it or give it a comment, kept between scans.
5. **Shut down or restart** a Windows computer, with a time-out and a message, and cancel a shutdown that is still
   counting down.
6. **Favorites:** a second list of the devices you keep an eye on, kept between starts. Add devices from the menu or
   drag them onto the Favorites tab. Scan only the favorites with one click.
7. **Search** the list as you type, and show or hide alive, dead and unknown devices.
8. **Save and print:** save the list or the chosen devices as HTML, XML or CSV, print it or see a print preview; scan
   the ranges in a text file; load favorites from an XML file.
9. **Updates itself:** it finds a newer version on GitHub, downloads it, checks it against GitHub's SHA-256
   fingerprint and installs it, after you agree.

## Settings

Settings > Options... has five sections:

1. **General:** language (the one in use at the top), theme (Light, Dark or Follow the system), alternate row colours,
   UI scaling from 50% to 200%, how often to check for updates (Daily, Weekly, Monthly or Never), and Delete stored
   data. A language chosen shows at once.
2. **Performance:** high-accuracy scanning, the scanning speed, and the character set of NetBIOS names.
3. **Profiles, Services:** what to look for on each device, in one list of ticks. A profile is a named set of
   ticks: shared folders and printers, NetBIOS group, active user, date and time, and any of the services. Default,
   All services, and suggestions such as Web, Email and Printers to start from; the Profile button makes, renames
   and deletes them. Below come the services, in groups: 37 common ones to start with, and your own. Each service
   has its ports (`22, 25, 8876-8889`) on TCP, UDP or both, and a service type (SMTP, SSH, DNS, ...) that decides
   how it is asked, on any port. The list has the columns Name, Ports, Protocol and Service type, sorts by any of
   them, and takes services from one group to another by dragging. The (i) button opens a pane with the details of
   the chosen row. The three dots save and load a profile, and import and export the services; Restore Defaults
   reads the program's own services file again. The Profile box beside the range box picks the profile for the next scan.
4. **Fingerprints:** recognize a program by a conversation with its port, such as Nextcloud on port 443, which
   otherwise looks like any web server. A fingerprint is a list of steps: SEND a line, GET a web page, ACCEPT or
   REJECT a reply that holds a text, AND or OR to group those checks, and WAIT. Choose a fingerprint as a service's
   service type: the device then shows "HTTPS (443) Nextcloud" as soon as the conversation succeeds, and
   "SMTP (25) Exim" for a mail server. Encrypted or plain, the program finds out by itself. A fingerprint has the
   service type its conversation speaks and its default ports, which a new service of that type starts with.
5. **The program's own files:** the predefined services, groups and profiles are in `data/services.json`, and 20
   fingerprints (Nextcloud, Immich, Plex, Emby, Home Assistant, DirectAdmin, Exim and others) in
   `data/fingerprints.json`. The program reads them at its first start; Restore Defaults and the three dots' Import
   read them again. Changing them changes no code.
6. **Keyboard shortcuts:** a key, or several, for every command.
7. **Apps:** app links: the programs, or the desktop's own program, that open the services found, each with its
   command-line options and values such as `{ip}` and `{port}`; every service has one default.

![Settings, General (light theme)](images/readme/settings-light.png)

*Settings > General, light theme.*

![Settings, Profiles, Services, with the details pane open (dark theme)](images/readme/profiles-services-dark.png)

*Settings > Profiles, Services, dark theme, with the details pane open.*

## Installing

Download the package for your system from the
[releases page](https://github.com/rob-vandenberg/chrono-ip-scanner/releases):

| System | Package |
|---|---|
| Debian, Ubuntu, Linux Mint and others | `chrono-ip-scanner-<version>-linux-x86_64.deb` |
| Fedora, openSUSE and others | `chrono-ip-scanner-<version>-linux-x86_64.rpm` |
| Windows | `chrono-ip-scanner-<version>-windows-x64-setup.exe` |

Open the package with your software installer, or install it from a terminal, for example:

```bash
sudo apt install ./chrono-ip-scanner-1.3.117-linux-x86_64.deb
```

The package brings everything the program itself needs. For some of its tools it uses programs of your system, which
the package installs as well: the Samba client tools (shared folders, date, shut down), `traceroute` and `ping`.
Telnet, SSH and RDP use the programs you have installed for them.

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
