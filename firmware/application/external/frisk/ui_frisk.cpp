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

#include "ui_frisk.hpp"
#include "ui_fileman.hpp"
#include "ui_freqman.hpp"
#include "baseband_api.hpp"
#include "file.hpp"
#include "oversample.hpp"
#include "ui_font_fixed_8x16.hpp"
#include "file_path.hpp"

using namespace portapack;
using namespace ui;

namespace ui::external_app::frisk {


void FriskLogger::log_raw_data(const std::string& data) {
    log_file.write_entry(data);
}

void FriskView::focus() {
    field_frequency.focus();
}

FriskView::FriskView(NavigationView& nav)
    : nav_{nav},
    msgCounter(0) {
    int bitrate = 25000;

    baseband::run_image(portapack::spi_flash::image_tag_fskrx);
    //baseband::run_prepared_image(portapack::memory::map::m4_code.base());
    receiver_model.set_baseband_bandwidth(250000);
    receiver_model.set_modulation(ReceiverModel::Mode::NarrowbandFMAudio);
    int sample_rate = receiver_model.sampling_rate();//3072000
    uint32_t samplePerSymbol = ceil((float)(sample_rate) / (float)(bitrate));
    add_children({
        &rssi, 
        &field_frequency, 
        &text_debug
    });

    field_frequency.set_step(100);
    field_frequency.set_value(868960000);
    text_debug.set("Received pkt: " + to_string_dec_uint(this->msgCounter));
    
    baseband::set_fsk(samplePerSymbol, 0x05df8ebd, 4, 0xAAAAAAAA, 8, 16);//122

    logger = std::make_unique<FriskLogger>();
    logger->append(logs_dir / u"FRISK.TXT");
    logger->log_raw_data("Starting...");
    logger->log_raw_data("Sample rate is: "+ to_string_dec_uint(sample_rate));
    logger->log_raw_data("Samples per symbol: "+ to_string_dec_uint(samplePerSymbol));

    receiver_model.enable();
}

void FriskView::on_data(uint8_t* data, uint16_t dataLen) {
    this->msgCounter++;
    text_debug.set("Received pkt: " + to_string_dec_uint(this->msgCounter));
    if (logger)
        logger->log_raw_data("Received " + to_string_dec_uint(dataLen)+"bytes");
}


FriskView::~FriskView() {
    receiver_model.disable();
    baseband::shutdown();
}

}  // namespace ui::external_app::frisk
