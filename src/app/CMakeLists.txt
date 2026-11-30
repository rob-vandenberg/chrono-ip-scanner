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
# src/app/CMakeLists.txt 0.0.13

# --- Version history ----------------------------------------------------
# v0.0.13: Installed at the root of the program folder, as the packages hold it
# v0.0.2: Initial release

qt_add_executable(chrono-ip-scanner
    main.cpp
)
target_link_libraries(chrono-ip-scanner PRIVATE chrono_ip_scanner_ui)
chrono_ip_scanner_strict_warnings(chrono-ip-scanner)

install(TARGETS chrono-ip-scanner RUNTIME DESTINATION .)
chrono_ip_scanner_add_translations(chrono-ip-scanner)
