/*
 * Copyright (C) 2025 Neb
 *
 * This file is part of PortaPack.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file COPYING.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street,
 * Boston, MA 02110-1301, USA.
 */

#include "ui.hpp"
#include "ui_frisk.hpp"
#include "ui_navigation.hpp"
#include "external_app.hpp"

namespace ui::external_app::frisk {
void initialize_app(ui::NavigationView& nav) {
    nav.push<FriskView>();
}
}  // namespace ui::external_app::frisk

extern "C" {

__attribute__((section(".external_app.app_frisk.application_information"), used)) application_information_t _application_information_frisk = {
    /*.memory_location = */ (uint8_t*)0x00000000,
    /*.externalAppEntry = */ ui::external_app::frisk::initialize_app,
    /*.header_version = */ CURRENT_HEADER_VERSION,
    /*.app_version = */ VERSION_MD5,

    /*.app_name = */ "Frisk",
    /*.bitmap_data = */
    {
        0xC0,
        0x00,
        0x20,
        0x01,
        0x10,
        0x02,
        0x10,
        0x3A,
        0x10,
        0x02,
        0x10,
        0x1A,
        0x10,
        0x02,
        0xD0,
        0x3A,
        0xD0,
        0x02,
        0xD0,
        0x1A,
        0xD0,
        0x02,
        0xE8,
        0x05,
        0xE8,
        0x05,
        0xC8,
        0x04,
        0x10,
        0x02,
        0xE0,
        0x01},
    /*.icon_color = */ ui::Color::red().v,
    /*.menu_location = */ app_location_t::RX,
    /*.desired_menu_position = */ -1,

    // this has to be the biggest baseband used by the app. 
    /*.m4_app_tag = portapack::spi_flash::image_tag_fskrx */ {'P', 'F', 'S', 'R'},
    /*.m4_app_offset = */ 0x00000000,  // will be filled at compile time
};
}
