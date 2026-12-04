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
# src/core/CMakeLists.txt 1.3.114

# --- Version history ----------------------------------------------------
# v1.3.114: app_links (changelist BZ)
# v1.2.105: Windows (D-017): MSVC warnings, D-Bus on Linux only, the Windows libraries
# v1.1.69: default_data in place of service_catalog
# v1.1.65: port_line.h
# v1.1.60: Fingerprints and their conversations
# v1.0.36: The scan profiles; the 1.0.32 own services are part of the services list
# v1.0.34: Service types
# v1.0.33: The services list
# v1.0.32: The service catalogue, the port notation, the custom services and the service probe
# v0.0.12: The release check
# v0.0.11: Device lists as HTML, XML and CSV
# v0.0.10: Remote shutdown
# v0.0.9: Wake-On-LAN
# v0.0.7: Names and resources
# v0.0.6: Ranges, the local network, manufacturers, the ARP table, the probe and the scanner
# v0.0.5: The device
# v0.0.2: Initial release

# What the program does, without any window: it never includes Qt Widgets.
qt_add_library(chrono_ip_scanner_core STATIC
    app_links.cpp
    app_links.h
    arp_table.cpp
    arp_table.h
    device.cpp
    device.h
    device_export.cpp
    device_export.h
    ip_ranges.cpp
    ip_ranges.h
    local_network.cpp
    local_network.h
    manufacturers.cpp
    name_lookup.cpp
    name_lookup.h
    manufacturers.h
    probe.cpp
    release_check.cpp
    release_check.h
    remote_shutdown.cpp
    remote_shutdown.h
    resource_probe.cpp
    resource_probe.h
    port_list.cpp
    port_list.h
    probe.h
    scan_profiles.cpp
    scan_profiles.h
    scanner.cpp
    default_data.cpp
    default_data.h
    service_list.cpp
    service_list.h
    port_line.h
    fingerprint.cpp
    fingerprint.h
    conversation.cpp
    conversation.h
    service_type.cpp
    service_type.h
    service_probe.cpp
    service_probe.h
    scanner.h
    wake_on_lan.cpp
    wake_on_lan.h
    version.cpp
    version.h
)
target_include_directories(chrono_ip_scanner_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(chrono_ip_scanner_core PUBLIC Qt6::Core Qt6::Network)
# Windows (D-017): sockets, ping and the neighbour table, the shared folders and the date, the connection as another
# user before a shutdown.
if(WIN32)
    target_link_libraries(chrono_ip_scanner_core PUBLIC ws2_32 iphlpapi netapi32 mpr)
endif()
# The manufacturer list from the public IEEE registry, carried inside the program (REQUIREMENTS.md, B6.6).
qt_add_resources(chrono_ip_scanner_core chrono_ip_scanner_data
    PREFIX "/"
    BASE "${PROJECT_SOURCE_DIR}"
    FILES "${PROJECT_SOURCE_DIR}/data/manufacturers.tsv"
)
# The one place the version lives is the project() line of the top-level CMakeLists.txt (L-1).
target_compile_definitions(chrono_ip_scanner_core PRIVATE CHRONO_IP_SCANNER_VERSION="${PROJECT_VERSION}")
chrono_ip_scanner_strict_warnings(chrono_ip_scanner_core)
