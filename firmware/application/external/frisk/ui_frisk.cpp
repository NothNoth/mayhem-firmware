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

const uint32_t bitrate = 25000;// According to https://github.com/fabriceangerard/frisquet-mqtt/tree/main
const uint32_t bandwidth = 166000;
const uint32_t frequency = 868960000;

#define _FSK_PROMISC

#ifdef _FSK_PROMISC
const uint32_t syncWord = 0xFFFFFFFF;
#else
const uint32_t syncWord = 0x05df8ebd;
#endif

void FriskLogger::log_raw_data(const std::string& data) {
    log_file.write_entry(data);
}

void FriskView::focus() {
    field_frequency.focus();
}

FriskView::FriskView(NavigationView& nav)
    : nav_{nav},
    msgCounter(0) {

    //Use FSK rx image
    baseband::run_image(portapack::spi_flash::image_tag_fskrx);
    receiver_model.initialize();
    receiver_model.set_baseband_bandwidth(bandwidth);
    //receiver_model.set_modulation(ReceiverModel::Mode::NarrowbandFMAudio);
    int sample_rate = receiver_model.sampling_rate();//3072000
    uint32_t samplePerSymbol = ceil((float)(sample_rate) / (float)(bitrate));
    field_frequency.set_step(100);
    field_frequency.set_value(frequency);
    
    baseband::set_fsk(samplePerSymbol, syncWord, 4, 0xAAAAAAAA, 8, 16);//122

    //Setup UI
    add_children({
        &field_frequency, 
        &field_rf_amp,
        &field_lna,
        &field_vga,
        &rssi, 
        &text_debug
    });

    text_debug.set("Received pkt: " + to_string_dec_uint(this->msgCounter));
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
