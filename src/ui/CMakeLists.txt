# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono IP Scanner, a program that finds the devices on a network.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU Affero General Public License version 3 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
# General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.

# --- Version ------------------------------------------------------------
# src/ui/CMakeLists.txt 1.5.160

# --- Version history ----------------------------------------------------
# v1.5.160: c_about_box and license_file in place of about_box; LICENSE no longer a resource (changelist DM)
# v1.5.131: program_restart, file_dialogs; the message box and file dialog icons (changelist CO)
# v1.3.114: settings/section_apps, app_link_window and app_links_draft (changelist BZ)
# v1.3.111: language_switch.cpp and .h: the language changes at once (changelist BW)
# v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
# v1.2.108: keyboard_shortcuts.cpp and .h, settings/section_shortcuts.cpp and .h (changelist BS)
# v1.2.105: Windows (D-017): MSVC warnings, D-Bus on Linux only, the Windows libraries
# v1.2.96: indented_menu_style.cpp and .h
# v1.2.88: The icons of the profile's New, Rename and Delete buttons
# v1.2.83: The chat icon of the Conversation column
# v1.2.73: conversation_editor in place of section_fingerprints and fingerprint_window (D-016)
# v1.1.66: window_spacing, name_dialog, window_place, info_pane
# v1.1.65: port_lines_editor
# v1.1.61: section_fingerprints and fingerprint_window
# v1.0.57: expand_collapse_header
# v1.0.55: round_button
# v1.0.53: pane_splitter
# v1.0.50: service_details
# v1.0.49: service_drag
# v1.0.47: service_actions and service_window; section_services gone into Profiles, Services
# v1.0.46: The eye icon of Hide unused
# v1.0.44: The Expand/Collapse button gets the double-arrow icon
# v1.0.43: The Expand/Collapse icon
# v1.0.37: Settings > Profiles
# v1.0.35: Settings > Services: the services list, its edit part and the shared draft
# v1.0.32: Settings sections Services and Custom services
# v0.0.29: The update: updater, its dialog box, Qt DBus for PackageKit
# v0.0.28: Our own close icon
# v0.0.23: Our own OK and Cancel icons
# v0.0.12: The About box and the licence text
# v0.0.11: Files, favorites, printing
# v0.0.10: The Shutdown options dialog box
# v0.0.9: The device commands, the Details pane, the dialog boxes
# v0.0.8: Settings sections Performance, Resources, Misc
# v0.0.6: The scan
# v0.0.5: The main window
# v0.0.4: The program icon and every icon, light and dark
# v0.0.3: UI scaling, theme and the Settings window
# v0.0.2: Initial release

# The windows, in Qt Widgets. They only call the core.
qt_add_library(chrono_ip_scanner_ui OBJECT
    app_setup.cpp
    app_setup.h
    fixed_places.cpp
    fixed_places.h
    details_pane.cpp
    details_pane.h
    device_filter_model.cpp
    device_filter_model.h
    device_list_model.cpp
    device_list_model.h
    expand_collapse_header.cpp
    expand_collapse_header.h
    indented_menu_style.cpp
    indented_menu_style.h
    device_view.cpp
    device_tools.cpp
    device_tools.h
    device_view.h
    file_dialogs.cpp
    file_dialogs.h
    c_about_box.cpp
    c_about_box.h
    c_message_box.cpp
    fixed_dialog.cpp
    fixed_dialog.h
    main_window.cpp
    main_window.h
    main_window_actions.cpp
    main_window_files.cpp
    main_window_menus.cpp
    main_window_scan.cpp
    main_window_updates.cpp
    program_restart.cpp
    program_restart.h
    range_box.cpp
    range_box.h
    share_properties.cpp
    share_properties.h
    shutdown_dialog.cpp
    shutdown_dialog.h
    single_instance.cpp
    single_instance.h
    toolbar_icon.cpp
    keyboard_shortcuts.cpp
    keyboard_shortcuts.h
    language_switch.cpp
    language_switch.h
    license_file.cpp
    license_file.h
    toolbar_icon.h
    update_available_dialog.cpp
    update_available_dialog.h
    updater.cpp
    updater.h
    settings/app_link_window.cpp
    settings/app_link_window.h
    settings/app_links_draft.cpp
    settings/app_links_draft.h
    settings/appearance.cpp
    settings/appearance.h
    settings/exact_font.cpp
    settings/exact_font.h
    settings/pane_splitter.cpp
    settings/pane_splitter.h
    settings/program_scale.cpp
    settings/program_scale.h
    settings/round_button.cpp
    settings/round_button.h
    settings/scaled_sizes.cpp
    settings/scaled_sizes.h
    settings/scaled_style.cpp
    settings/scaled_style.h
    settings/section_general.cpp
    settings/section_general.h
    settings/section_apps.cpp
    settings/section_apps.h
    settings/section_scanning.cpp
    settings/section_shortcuts.cpp
    settings/section_shortcuts.h
    settings/conversation_editor.cpp
    settings/info_pane.cpp
    settings/info_pane.h
    name_dialog.cpp
    name_dialog.h
    window_place.cpp
    window_place.h
    window_spacing.cpp
    window_spacing.h
    settings/port_lines_editor.cpp
    settings/port_lines_editor.h
    settings/conversation_editor.h
    settings/section_profiles.cpp
    settings/section_profiles.h
    settings/section_scanning.h
    settings/scan_setup_draft.cpp
    settings/scan_setup_draft.h
    settings/service_actions.cpp
    settings/service_actions.h
    settings/service_details.cpp
    settings/service_details.h
    settings/service_drag.cpp
    settings/service_drag.h
    settings/service_editor.cpp
    settings/service_editor.h
    settings/service_window.cpp
    settings/service_window.h
    settings/settings_section.cpp
    settings/settings_section.h
    settings/settings_section_registry.cpp
    settings/settings_section_registry.h
    settings/settings_window.cpp
    settings/settings_window.h
    settings/theme.cpp
    settings/theme_painter.cpp
    settings/theme_painter.h
    settings/theme.h
)
target_include_directories(chrono_ip_scanner_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(chrono_ip_scanner_ui PUBLIC chrono_ip_scanner_core Qt6::Widgets Qt6::Svg Qt6::Network Qt6::PrintSupport)
if(NOT WIN32)
    target_link_libraries(chrono_ip_scanner_ui PUBLIC Qt6::DBus)
endif()
qt_add_resources(chrono_ip_scanner_ui chrono_ip_scanner_assets
    PREFIX "/"
    BASE "${PROJECT_SOURCE_DIR}"
    FILES
        "${PROJECT_SOURCE_DIR}/art/chrono-ip-scanner.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/about.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/cancel.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/close.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/ok.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/alive.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/chat.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/collapse-all.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/dead.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/expand-collapse.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/expand-all.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/eye.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/explore.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/favorites.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/ftp.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/http.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/https.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/options.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/pause.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/print-preview.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/print.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/printer.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/profile-delete.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/profile-new.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/profile-rename.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/rdp.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/save.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/scan.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/search.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/shared-folder.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/stop.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/subnet-class-c.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/subnet-this.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/support.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/toolbar-more.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/unknown.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/wake-on-lan.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/drive.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/file.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/folder.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/folder-new.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/folder-up.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/go-back.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/go-forward.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/message-critical.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/message-information.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/message-question.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/message-warning.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/view-detail.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-dark/view-list.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/about.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/cancel.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/close.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/ok.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/alive.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/chat.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/collapse-all.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/dead.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/expand-collapse.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/expand-all.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/eye.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/explore.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/favorites.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/ftp.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/http.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/https.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/options.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/pause.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/print-preview.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/print.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/printer.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/profile-delete.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/profile-new.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/profile-rename.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/rdp.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/save.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/scan.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/search.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/shared-folder.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/stop.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/subnet-class-c.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/subnet-this.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/support.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/toolbar-more.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/unknown.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/wake-on-lan.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/drive.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/file.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/folder.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/folder-new.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/folder-up.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/go-back.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/go-forward.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/message-critical.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/message-information.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/message-question.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/message-warning.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/view-detail.svg"
        "${PROJECT_SOURCE_DIR}/art/icons-light/view-list.svg"
        "${PROJECT_SOURCE_DIR}/fonts/NotoSans-Regular.ttf"
        "${PROJECT_SOURCE_DIR}/fonts/NotoSans-Bold.ttf"
        "${PROJECT_SOURCE_DIR}/fonts/NotoSansMono-Regular.ttf"
)
chrono_ip_scanner_strict_warnings(chrono_ip_scanner_ui)

# The translations inside the window library, so the program and the tests run with the same US English plural forms.
chrono_ip_scanner_add_translations(chrono_ip_scanner_ui)
