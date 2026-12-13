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
# tests/integration/CMakeLists.txt 1.5.160

# --- Version history ----------------------------------------------------
# v1.5.160: test_about_box in place of test_about: the shared CAboutBox (changelist DM)
# v1.5.150: test_settings_scales, on an offscreen screen of 1920 x 1080 (changelist DH)
# v1.5.142: test_c_message_box (changelist CZ)
# v1.3.114: test_app_links_settings (changelist BZ)
# v1.3.111: test_language_change (changelist BW)
# v1.3.110: test_translations (changelist BV)
# v1.2.108: test_keyboard_shortcuts
# v1.2.73: No test_fingerprint_settings: the conversation is tested in test_service_settings (D-016)
# v1.1.61: test_fingerprint_settings
# v1.0.37: test_profile_settings
# v1.0.35: test_service_settings tests the new Services section
# v1.0.32: test_service_settings
# v0.0.29: test_update
# v0.0.12: test_about
# v0.0.11: test_files
# v0.0.10: test_shutdown
# v0.0.9: test_device_actions
# v0.0.6: test_scan
# v0.0.5: test_main_window
# v0.0.4: test_artwork
# v0.0.3: test_settings_window
# v0.0.2: Initial release

qt_add_executable(test_program_start test_program_start.cpp)
target_link_libraries(test_program_start PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_program_start)
chrono_ip_scanner_add_test(test_program_start)

qt_add_executable(test_settings_window test_settings_window.cpp)
target_link_libraries(test_settings_window PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_settings_window)
chrono_ip_scanner_add_test(test_settings_window)

qt_add_executable(test_artwork test_artwork.cpp)
target_link_libraries(test_artwork PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_artwork)
chrono_ip_scanner_add_test(test_artwork)

qt_add_executable(test_main_window test_main_window.cpp)
target_link_libraries(test_main_window PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_main_window)
chrono_ip_scanner_add_test(test_main_window)

qt_add_executable(test_scan test_scan.cpp)
target_link_libraries(test_scan PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_scan)
chrono_ip_scanner_add_test(test_scan)

qt_add_executable(test_device_actions test_device_actions.cpp)
target_link_libraries(test_device_actions PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_device_actions)
chrono_ip_scanner_add_test(test_device_actions)

qt_add_executable(test_shutdown test_shutdown.cpp)
target_link_libraries(test_shutdown PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_shutdown)
chrono_ip_scanner_add_test(test_shutdown)

qt_add_executable(test_files test_files.cpp)
target_link_libraries(test_files PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_files)
chrono_ip_scanner_add_test(test_files)

qt_add_executable(test_about_box test_about_box.cpp)
target_link_libraries(test_about_box PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_about_box)
chrono_ip_scanner_add_test(test_about_box)

qt_add_executable(test_update test_update.cpp)
target_link_libraries(test_update PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_update)
chrono_ip_scanner_add_test(test_update)

qt_add_executable(test_service_settings test_service_settings.cpp)
target_link_libraries(test_service_settings PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_service_settings)
chrono_ip_scanner_add_test(test_service_settings)

qt_add_executable(test_profile_settings test_profile_settings.cpp)
target_link_libraries(test_profile_settings PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_profile_settings)
chrono_ip_scanner_add_test(test_profile_settings)

qt_add_executable(test_keyboard_shortcuts test_keyboard_shortcuts.cpp)
target_link_libraries(test_keyboard_shortcuts PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_keyboard_shortcuts)
chrono_ip_scanner_add_test(test_keyboard_shortcuts)

qt_add_executable(test_translations test_translations.cpp)
target_link_libraries(test_translations PRIVATE chrono_ip_scanner_ui Qt6::Test)
target_compile_definitions(test_translations PRIVATE TRANSLATIONS_DIR="${PROJECT_SOURCE_DIR}/translations")
chrono_ip_scanner_strict_warnings(test_translations)
chrono_ip_scanner_add_test(test_translations)

qt_add_executable(test_app_links_settings test_app_links_settings.cpp)
target_link_libraries(test_app_links_settings PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_app_links_settings)
chrono_ip_scanner_add_test(test_app_links_settings)

qt_add_executable(test_language_change test_language_change.cpp)
target_link_libraries(test_language_change PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_language_change)
chrono_ip_scanner_add_test(test_language_change)

qt_add_executable(test_c_message_box test_c_message_box.cpp)
target_link_libraries(test_c_message_box PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_c_message_box)
chrono_ip_scanner_add_test(test_c_message_box)

# Every scale from 50% to 200%, on an offscreen screen of 1920 x 1080 so the large scales are not held back by the screen
# (application-requirements.md, section 10.8, trap 19).
qt_add_executable(test_settings_scales test_settings_scales.cpp)
target_link_libraries(test_settings_scales PRIVATE chrono_ip_scanner_ui Qt6::Test)
chrono_ip_scanner_strict_warnings(test_settings_scales)
chrono_ip_scanner_add_test(test_settings_scales)
set_tests_properties(test_settings_scales PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_CURRENT_SOURCE_DIR}/screen-1920x1080.json;CHRONO_IP_SCANNER_DATA=${PROJECT_SOURCE_DIR}/data;CHRONO_IP_SCANNER_DOCUMENTS=${CMAKE_CURRENT_BINARY_DIR}/documents")
