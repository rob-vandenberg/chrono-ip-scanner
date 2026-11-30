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
# src/core/CMakeLists.txt 0.0.5

# --- Version history ----------------------------------------------------
# v0.0.5: The device
# v0.0.2: Initial release

# What the program does, without any window: it never includes Qt Widgets.
qt_add_library(chrono_ip_scanner_core STATIC
    device.cpp
    device.h
    version.cpp
    version.h
)
target_include_directories(chrono_ip_scanner_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(chrono_ip_scanner_core PUBLIC Qt6::Core Qt6::Network)
# The one place the version lives is the project() line of the top-level CMakeLists.txt (L-1).
target_compile_definitions(chrono_ip_scanner_core PRIVATE CHRONO_IP_SCANNER_VERSION="${PROJECT_VERSION}")
chrono_ip_scanner_strict_warnings(chrono_ip_scanner_core)
