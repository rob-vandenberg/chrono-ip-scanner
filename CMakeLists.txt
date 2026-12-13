# SPDX-License-Identifier: AGPL-3.0-only

cmake_minimum_required(VERSION 3.21)
project(chrono-ip-scanner VERSION 1.5.161 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 1.5.161

# --- Version history ----------------------------------------------------
# v1.5.161: Windows centred by their content on the main window's content (changelist DN)
# v1.5.160: The shared CAboutBox replaces the program's own About window; scroll bars of section 2.6 (changelist DM)
# v1.5.159: The About box License text box border: frame colour, rounded corners
# v1.5.158: The About box scroll bar has no border
# v1.5.157: The About box scroll bar handle: no margin at its ends
# v1.5.156: Scroll bars: the groove colours and the handle margin of the requirements
# v1.5.155: Check Now's answer keeps the window's height
# v1.5.154: Page Up and Page Down open the previous and next section of Settings (changelist DL)
# v1.5.153: The Check Now answer lasts only while Settings is open (changelist DK)
# v1.5.152: Every dialog box modal; the automatic update offer the one exception (changelist DJ)
# v1.5.151: The slider as in Chrono Thumbnails; Settings always measured; Qt's boxes 24 above buttons (changelist DI)
# v1.5.150: Settings fits at every scale; the Details strip 10 pixels in scrollbar_handle (changelist DH)
# v1.5.149: Settings opens again after its close button and Discard or Save (changelist DG)
# v1.5.148: Audit against the master: titles, window buttons, sizes at 100%, framed shortcuts (changelist DF)
# v1.5.147: CMessageBox 1.0.3: QMessageBox's gaps at the nearest multiple of 6 (changelist DE)
# v1.5.146: CMessageBox 1.0.2: every gap by the spacing standard; no reference to one program (changelist DD)
# v1.5.145: CMessageBox 1.0.1: setTextWidth as agreed, checked side by side with QMessageBox (changelist DC)
# v1.5.144: The Details key in Settings > Profiles, Services (changelist DB)
# v1.5.143: CMessageBox a complete drop-in replacement for QMessageBox (changelist DA)
# v1.5.142: CMessageBox, a message box of our own that scales, replaces QMessageBox (changelist CZ)
# v1.5.141: The Details strip always shown, click only; Ctrl+B for the Details pane (changelist CY)
# v1.5.140: The Details pane opens outward: the window grows and shrinks with it (changelist CX)
# v1.5.139: The Settings window first and at least 760 x 596: sidebar and Factory reset level (changelist CW)
# v1.5.138: Performance in two groups, Scanning and NetBIOS names charset (changelist CV)
# v1.5.137: The Settings window at least 760 x 600 of content (changelist CU)
# v1.5.136: 24 pixels before the × of a shortcut (changelist CT)
# v1.5.135: Alternating background color in tables (changelist CS)
# v1.5.134: The slider as tall as its handle reaches; tick marks with flat ends (changelist CR)
# v1.5.133: The slider and the number boxes drawn from the named colours (changelist CQ)
# v1.5.132: The Language list without a line; the factory reset deletes the Documents folder too (changelist CP)
# v1.5.131: Settings, theme, factory reset, updater and About box follow application-requirements.md (changelist CO)
# v1.4.130: The version raised by one (the owner)
# v1.4.129: The Windows icon is made from art/chrono-ip-scanner.svg at every build (G-51), no longer a stored .ico
# v1.4.128: The About box builds on Windows again (a float, not a double)
# v1.4.127: The About box follows APPLICATION-REQUIREMENTS.md section 6; LICENSE without hard wraps (changelist CM)
# v1.4.126: The About box's lines 16 pixels from the icon and from the licence text (the owner)
# v1.4.125: 13 pixels between the About box's icon and the licence text (changelist CK)
# v1.4.124: The About box's three lines are as high as the icon (changelist CJ)
# v1.4.123: The version raised to 1.4 (the owner)
# v1.3.122: A tick in Settings > Profiles, Services turns Apply on (changelist CI)
# v1.3.121: The masters' package names: -amd64.deb, -x86_64.rpm, -setup.exe
# v1.3.120: POST and SHOW; VMware ESXi with its version; the Documents copy renewed
# v1.3.119: The service names line up, with or without an icon
# v1.3.118: The package names without the system
# v1.3.117: Hyphens in every package name; the updater finds the Windows setup
# v1.3.116: The app cards' three dots on a circle, a double-click edits
# v1.3.115: The example of an app link uses a documentation address
# v1.3.114: App links in Settings > Apps, one default per service; the heading Factory reset (changelist BZ, BY)
# v1.3.113: Misc split into General, Performance and Apps; the language in use first (changelist BX)
# v1.3.112: The dropdowns of General and Misc widen for a language's longer words (Q190)
# v1.3.111: The language changes at once, without a restart (changelist BW)
# v1.3.110: Twelve languages, Qt's own texts in each, the Japanese font (changelist BV)
# v1.3.109: Every shown text translatable; the US English template and plural file; version 1.3 (the owner) (changelist BT)
# v1.2.108: Settings > Keyboard shortcuts: every action can have keys, several each (changelist BS)
# v1.2.107: Every frame line at every scale (changelist BR)
# v1.2.106: A window program on Windows, with its icon (changelist BQ)
# v1.2.105: Windows (D-017): MSVC warnings, D-Bus on Linux only, the Windows libraries
# v1.2.104: One row per port for the services with a conversation (changelist BN)
# v1.2.103: The layered Only ticks: a level filters once a tick right under it is on (changelist BM)
# v1.2.102: Only listening covers the rows without a fingerprint; the Favorites list is never filtered (changelist BL)
# v1.2.101: Shortcuts for the Show and Only ticks (changelist BK)
# v1.2.100: The Only ticks side by side under Show alive, each adding its own rows (changelist BJ)
# v1.2.99: Only recognized and Only unrecognized also hide the fingerprint rows of the unticked kind (changelist BI)
# v1.2.98: The View menu keeps the program's style (outlined tick boxes); its ticks never greyed but follow the tree (changelist BH)
# v1.2.97: View > Show alive with the Only ticks under it; silent only when the ports were asked; favorites count as known (changelist BG)
# v1.2.96: View filters, sticky Expand/Collapse, Apply greyed without changes, Profile dropdown of 16 rows (changelist BF)
# v1.2.95: No tooltips in the device list (changelist BE)
# v1.2.94: Scan right after Stop starts at once (changelist BD)
# v1.2.93: The full blue band under a device (changelist BC)
# v1.2.92: 12 pixels around the list (changelist BB)
# v1.2.91: View > Fit columns (changelist BA)
# v1.2.90: Show unrecognized; the Details pane on a handle with (i), Print and Save on the tab bar (changelist AZ)
# v1.2.89: Scan empties the Results list (changelist AY)
# v1.2.88: The profile's icon buttons (changelist AX)
# v1.2.87: --dark and --light; Apply in Settings (changelist AW)
# v1.2.86: The profiles section opens with the profile last shown there (changelist AV)
# v1.2.85: The empty "Choose…" step; the conversation's message below the frame (changelist AU)
# v1.2.84: [+] grows a window without spare room by one row (changelist AT)
# v1.2.83: The conversation scrolls from 9 steps; the Conversation column (changelist AS)
# v1.2.82: New profile starts with nothing ticked (changelist AR)
# v1.2.81: The service window grows and shrinks with the steps (changelist AQ)
# v1.2.80: The Fingerprint checkbox switches a conversation on and off (changelist AP)
# v1.2.79: Service window 640 wide, the fields take the width, the button 4 lower (changelist AO)
# v1.2.78: The conversation keeps its height; more room goes below it (changelist AN)
# v1.2.77: Opens with the conversation; step rows as high as their buttons (changelist AM)
# v1.2.76: Service window: the profiles beside the fields, the conversation below over the full width (changelist AL)
# v1.2.75: The service window in two columns (changelist AK)
# v1.2.74: "not recognized" after a conversation that does not match; Fingerprint greyed on UDP only (changelist AJ)
# v1.2.73: A fingerprint is a service with a conversation; version 1.2 (the owner) (changelist AI)
# v1.1.72: The Windows resources rows act like every row; Import brings in both HTTP and both HTTPS (changelist AH)
# v1.1.71: Import gives a profile that is there the ticks it lacks
# v1.1.70: Ticking all or none, Restore Defaults asks first, the program's files in Documents, icons follow the theme (changelist AF)
# v1.1.69: Services, profiles and fingerprints from the program's JSON files; fingerprints with a service type (changelist AE)
# v1.1.68: No built-in fingerprints; they come from a file (changelist AB)
# v1.1.67: The Profiles, Services columns start at fixed shares (changelist AA)
# v1.1.66: Section 2 of the application requirements in every window but the main one; Fingerprints grid and pane (changelist Z)
# v1.1.65: Default ports for fingerprints; the service window reordered (changelist Y)
# v1.1.64: More fingerprints, their import and export; every dropdown downward; Settings spacing (changelist X)
# v1.1.63: The predefined fingerprints (changelist W, part 4)
# v1.1.62: Fingerprints in services and profile files (changelist W, part 3)
# v1.1.61: Settings > Fingerprints and the fingerprint window (changelist W, part 2)
# v1.1.60: Fingerprints: a service recognized by a conversation (changelist W, part 1)
# v1.0.59: Frames at their real size, column shares kept and remembered (changelist V)
# v1.0.58: Settings margins 12 pixels on all sides (changelist U)
# v1.0.57: Expand/Collapse in the device lists' header (changelist T)
# v1.0.56: Round buttons 28 pixels, dots centred (changelist S)
# v1.0.55: Round hover for (i) and the three dots (changelist R)
# v1.0.54: The three dots and the pane handle
# v1.0.53: Layout of Profiles, Services (changelist Q)
# v1.0.52: Requirement items in comments written so the push scan reads no address in them
# v1.0.51: Enter and Esc in the Settings window (changelist P, part 5)
# v1.0.50: Search in port ranges and the info pane (changelist P, part 4)
# v1.0.49: Several rows, drag and drop, the right-click menu and keys (changelist P, part 3)
# v1.0.48: In profiles: in the service window (changelist P, part 2)
# v1.0.47: Profiles, Services in one section (changelist P, part 1)
# v1.0.46: Hide unused in the Profiles list
# v1.0.45: The Expand/Collapse button in a header cell of its own; its icon two plain triangles
# v1.0.44: The Expand/Collapse button shows the double-arrow icon
# v1.0.43: The Profiles list, second round: Expand/Collapse, remembered groups, columns always fill, double-click
# v1.0.42: The Profiles list in columns, sorted by a click on a header; Expand all and Collapse all
# v1.0.41: The Profiles and Services sections reworked (D-009)
# v1.0.40: Comments point at the renumbered requirement sections
# v1.0.39: UI scaling: the chosen service in view, no empty message line
# v1.0.38: The Profile dropdown in the main window; a long scan asks first
# v1.0.37: Settings > Profiles replaces Resources
# v1.0.36: The scan profiles
# v1.0.35: Settings > Services: the services list with its edit part
# v1.0.34: Service types
# v1.0.33: The services list
# v1.0.32: Settings > Services and Custom services (the owner chose version 1.0.32)
# v0.0.31: Version raised to test the update
# v0.0.30: Close after the install closes only the box
# v0.0.29: The update as in Chrono Vault; Qt DBus for PackageKit
# v0.0.28: Our own Yes, No and Close icons
# v0.0.27: The range box has the keyboard focus at the start
# v0.0.26: Every toolbar button but Scan square
# v0.0.25: The dragged rows 30% opaque
# v0.0.24: Results dragged onto the Favorites tab are added to the favorites
# v0.0.23: Tabs and the Scan word scale correctly; our own OK and Cancel icons
# v0.0.22: Windows open centred on the main window the first time
# v0.0.21: The owner's first-start size and column widths; --reset
# v0.0.20: The Scan button 26 pixels narrower; rows 24 pixels high; larger row icons
# v0.0.19: Lower toolbar buttons; Scan's icon and word in its middle
# v0.0.18: The version in the window title; the release script says why an install failed
# v0.0.17: Toolbar buttons with a permanent frame
# v0.0.16: CUPS for printing in the packages
# v0.0.15: The builder image uses Ubuntu's Dutch mirror
# v0.0.14: The owner's new program icon
# v0.0.13: The release packages
# v0.0.12: Help: the support page and the About box
# v0.0.11: Files, favorites, printing
# v0.0.10: Shut down and Abort shut down
# v0.0.9: The device commands and the Details pane
# v0.0.8: Settings sections
# v0.0.7: Names and resources
# v0.0.6: Ranges, alive check, manufacturers, the scan
# v0.0.5: The main window
# v0.0.4: The artwork
# v0.0.3: UI scaling, theme, Settings window
# v0.0.2: The build: core, windows, program, tests, translations
# v0.0.1: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHRONO_IP_SCANNER_BUILD_TESTS "Build the tests (a release build leaves them out)" ON)
option(CHRONO_IP_SCANNER_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Concurrent Gui Network PrintSupport Svg Widgets Test LinguistTools)
# PackageKit, for the update, is reached over D-Bus on Linux only (D-017).
if(NOT WIN32)
    find_package(Qt6 6.8 REQUIRED COMPONENTS DBus)
endif()
qt_standard_project_setup(REQUIRES 6.8)

include(cmake/ChronoIpScannerBuild.cmake)
include(cmake/ChronoIpScannerTranslations.cmake)

add_subdirectory(src/core)
add_subdirectory(src/ui)
add_subdirectory(src/app)

if(CHRONO_IP_SCANNER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
