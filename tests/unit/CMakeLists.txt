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
# tests/unit/CMakeLists.txt 1.3.114

# --- Version history ----------------------------------------------------
# v1.3.114: test_app_links (changelist BZ)
# v1.1.60: test_fingerprint
# v1.0.36: test_scan_profiles
# v1.0.33: test_service_list
# v1.0.32: test_services
# v0.0.29: test_release_check
# v0.0.11: test_device_export
# v0.0.7: test_resources
# v0.0.6: test_scan_parts
# v0.0.2: Initial release

qt_add_executable(test_version test_version.cpp)
target_link_libraries(test_version PRIVATE chrono_ip_scanner_core Qt6::Test)
target_compile_definitions(test_version PRIVATE CHRONO_IP_SCANNER_PROJECT_VERSION="${PROJECT_VERSION}")
chrono_ip_scanner_strict_warnings(test_version)
chrono_ip_scanner_add_test(test_version)

qt_add_executable(test_scan_parts test_scan_parts.cpp)
target_link_libraries(test_scan_parts PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_scan_parts)
chrono_ip_scanner_add_test(test_scan_parts)

qt_add_executable(test_resources test_resources.cpp)
target_link_libraries(test_resources PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_resources)
chrono_ip_scanner_add_test(test_resources)

qt_add_executable(test_device_export test_device_export.cpp)
target_link_libraries(test_device_export PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_device_export)
chrono_ip_scanner_add_test(test_device_export)

qt_add_executable(test_release_check test_release_check.cpp)
target_link_libraries(test_release_check PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_release_check)
chrono_ip_scanner_add_test(test_release_check)

qt_add_executable(test_services test_services.cpp)
target_link_libraries(test_services PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_services)
chrono_ip_scanner_add_test(test_services)

qt_add_executable(test_app_links test_app_links.cpp)
target_link_libraries(test_app_links PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_app_links)
chrono_ip_scanner_add_test(test_app_links)

qt_add_executable(test_service_list test_service_list.cpp)
target_link_libraries(test_service_list PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_service_list)
chrono_ip_scanner_add_test(test_service_list)

qt_add_executable(test_scan_profiles test_scan_profiles.cpp)
target_link_libraries(test_scan_profiles PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_scan_profiles)
chrono_ip_scanner_add_test(test_scan_profiles)

qt_add_executable(test_fingerprint test_fingerprint.cpp)
target_link_libraries(test_fingerprint PRIVATE chrono_ip_scanner_core Qt6::Test)
chrono_ip_scanner_strict_warnings(test_fingerprint)
chrono_ip_scanner_add_test(test_fingerprint)
