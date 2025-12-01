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
#include "ui_spectrum.hpp"
#include "file_path.hpp"

using namespace portapack;
using namespace ui;

namespace ui::external_app::frisk {

const uint32_t bitrate = 25000;// According to https://github.com/fabriceangerard/frisquet-mqtt/tree/main
const uint32_t default_sample_rate = 1750000;//166000;
const uint32_t frequency = 868960000; //868,96MHz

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
void FriskView::updateSampleRate(int32_t newSampleRate) {
    //Stop previous receiver
    receiver_model.disable();

    //Setup new one
    baseband::set_sample_rate(newSampleRate, get_oversample_rate(snewSampleRater));
    receiver_model.set_sampling_rate(get_actual_sample_rate(newSampleRate));
    receiver_model.set_baseband_bandwidth(filter_bandwidth_for_sampling_rate(newSampleRate));
    receiver_model.set_target_frequency(frequency);
    //receiver_model.set_modulation(ReceiverModel::Mode::NarrowbandFMAudio);

    //Compute sample per symbol
    uint32_t samplePerSymbol = ceil((float)(newSampleRate) / (float)(bitrate));
    receiver_model.enable();
    baseband::set_fsk(samplePerSymbol, syncWord, 4, 0xAAAAAAAA, 8, 16);//122
    baseband::set_fsk_data(128, samplePerSymbol, 4000, 256); //FIXME : not fully sure what it is

    currentSampleRate = newSampleRate;

    if (logger) {
        logger->log_raw_data("Sample rate is: "+ to_string_dec_uint(currentSampleRate));
        logger->log_raw_data("Samples per symbol: "+ to_string_dec_uint(samplePerSymbol));
    }
}

FriskView::FriskView(NavigationView& nav)
    : nav_{nav},
    msgCounter(0),
    currentSampleRate(default_sample_rate) {

    //Setup logs
    logger = std::make_unique<FriskLogger>();
    logger->append(logs_dir / u"FRISK.TXT");
    logger->log_raw_data("Starting...");

    //Use FSK rx image
    baseband::run_image(portapack::spi_flash::image_tag_fskrx);
    
    //Setup default RF config
    receiver_model.initialize();
    updateSampleRate(currentSampleRate);

    //When changing sample rate, update receiver and baseband
    sampleRate.set_value(default_sample_rate);
    sampleRate.on_change = [this](int32_t v) {
        updateSampleRate(v);
        if (logger)
            logger->log_raw_data("Bw set to " + to_string_dec_uint(v));
    };
    
    //Setup UI
    add_children({
        &text_freq,
        &field_frequency, 
        &text_rf_amp,
        &field_rf_amp,
        &text_lna,
        &field_lna,
        &text_vga,
        &field_vga,
        &text_sample_rate,
        &sampleRate,
        &text_debug,
        &rssi, 
    });
    field_frequency.set_step(100);
    field_frequency.set_value(frequency);
    text_debug.set("Received pkt: " + to_string_dec_uint(this->msgCounter));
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
