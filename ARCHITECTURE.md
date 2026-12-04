# Architecture of Chrono IP Scanner

C++20 with Qt 6 Widgets, built with CMake (`cmake -S . -B build -G Ninja`, `cmake --build build`, `ctest --test-dir
build`).

1. `src/core/`: what the program does without any window (the scanner, ranges, files). Never includes Qt Widgets.
2. `src/ui/`: the windows. `app_setup` (names, Noto fonts, `-nograb`), `single_instance` (one running program per
   person, through a local socket that also carries the Wayland activation token), `main_window`.
3. `src/app/main.cpp`: the start: `-nograb`, single instance, the settings file
   (`~/.config/chrono-ip-scanner/chrono-ip-scanner.conf`), the translation, the main window.
4. `cmake/`: the shared warnings (errors) and the Poedit translation build (`update_translations`).
   `translations/` holds the US English template (`chrono-ip-scanner.ts`, Qt's format, and `chrono-ip-scanner.pot`,
   Poedit's), made by `update_translations` and made again with every change of a text, before its commit, so it
   always matches the code; and one `chrono-ip-scanner_<language>.po` per language. `chrono-ip-scanner_en_US.po`
   holds only the US English singular and plural of every count (`%n`). Every `.po` is compiled into the window
   library under `:/i18n`; `setUpApplication` installs US English, `main.cpp` another language after it.
   Every text a person sees goes through `tr()` (or `QCoreApplication::translate` with a fixed context outside a
   class), one whole sentence with `%1` where values go in, `%n` for a count; never a `tr()` of one's own, which
   `lupdate` cannot find. Machine-read texts (settings keys, file formats, protocol words) are never translated.
5. `tests/unit/` and `tests/integration/`: Qt Test, offscreen, 20 seconds at most each.
6. `src/ui/settings/`: taken from Chrono Rename (the owner, Q7). `program_scale`, `scaled_style`, `scaled_sizes`,
   `exact_font` scale the whole UI from 50% to 200% (REQUIREMENTS.md, Part A section 7); `appearance` and `theme`
   keep the theme, scale and language under `[appearance]`; `settings_window` with its sections from
   `settings_section_registry`, `section_general` first. `fixed_places` puts widgets at the reference program's
   places; `toolbar_icon` loads the light or dark icon.
7. `art/`: our own artwork. `chrono-ip-scanner.svg` (the program icon, in the chrono family's blue square with the
   orange clock) and `icons-light/`, `icons-dark/`: every icon on a 24-pixel grid with its lines on whole pixels
   (Chrono Rename's D-027), carried inside the program.
8. `src/core/device`: what a scan found out about an address (status, names, MAC, manufacturer, services, shares,
   the person's own name and comment).
9. The main window: `main_window` (the parts at the reference program's places, `placeParts`, the status bar),
   `main_window_menus` (every command, the menus and the two toolbars), `range_box` (the grey example),
   `device_list_model` (a device per row, its services and shares under it), `device_filter_model` (Show
   alive/dead/unknown, Search, the IP column sorted by number), `device_view` (the column menu, widths kept, the
   rows under a device drawn from the Name column on).
10. The scan, in `src/core/`: `ip_ranges` (what the range box takes, at most 65536 addresses), `local_network` (the
    IP and C buttons), `probe` (an ICMP echo through Linux's unprivileged ping socket, no root needed; a TCP knock),
    `arp_table` (MAC addresses from /proc/net/arp), `manufacturers` (`data/manufacturers.tsv`, from the public IEEE
    registry, carried inside the program; rebuilt by a private script), `scanner` (a pool of threads, Pause and
    Stop). `main_window_scan` joins it to the window.
11. Names and resources, in `src/core/`: `name_lookup` (the DNS name; the NetBIOS name, group and user through a
    node status request on UDP 137), `resource_probe` (the HTTP and HTTPS server name, the FTP greeting, RDP, the
    shares through `smbclient`, the date through `net time`). The scanner asks a living device for what Settings >
    Resources ticks.
12. `src/ui/settings/section_scanning`: Settings > Performance (high accuracy, speed 1 to 10 = 4 to 192 addresses at a
    time), Resources (what a living device is asked for) and Misc (the programs for SSH, Telnet, FTP and HTTP,
    alternate rows, the NetBIOS charset, Delete stored data). Their keys are in `scan_settings`.
13. The device commands: `main_window_actions` (the right-click menus of a device, a share and a service, Copy,
    Rescan, favorites, Rename and Edit comment kept per device under `[devices]`, the action toolbar),
    `device_tools` (Tools and Explore: terminal, browser, file manager, RDP program, Wake-On-LAN from
    `src/core/wake_on_lan`), `details_pane` (View > Show the Details pane), `fixed_dialog` (every dialog box: fixed
    size that scales, close button only, centred on the main window), `share_properties`.
14. Shut down: `src/core/remote_shutdown` (the `net rpc shutdown` and `abortshutdown` commands; the password in
    the environment, never on the command line), `shutdown_dialog` (the Shutdown options dialog box); run apart
    from the window in `main_window_actions`.
15. Files: `src/core/device_export` (HTML table as printed, XML with every field, CSV with a semicolon or a comma),
    `main_window_files` (Save as with the comma option, Scan from file, Load favorites, the favorites kept under
    [favorites], Print preview as a window that keeps its place, Print). Files are written aside and put in place
    at once (QSaveFile), so a full disk never leaves half a file.
16. Help: `about_box` (a window: name, version, copyright, the repository link, the AGPL-3.0 text from `LICENSE`
    carried inside the program, Check for update, Close), `src/core/release_check` (GitHub's latest release against
    this version). Help > Open the support page opens the repository.
17. The release: `build-release.sh` (taken from Chrono Rename): a builder image of Ubuntu 22.04 with our own Qt
    (`packaging/builder/`), the program folder with Qt's libraries and plugins inside it, `dist/` gets the .deb
    and the .rpm made with nfpm (`packaging/nfpm.yaml`, which also asks for the Samba tools, traceroute and ping),
    each tried in bare Ubuntu, Debian, Fedora and openSUSE containers, then the GitHub release. Needs podman, nfpm
    and gh, and the maintainer's contact in CHRONO_IP_SCANNER_MAINTAINER.
