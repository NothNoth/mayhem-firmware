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

#ifndef _UI_FRISK_H_
#define _UI_FRISK_H_

#include "ui.hpp"
#include "ui_language.hpp"
#include "ui_navigation.hpp"
#include "ui_receiver.hpp"
#include "ui_freq_field.hpp"
#include "app_settings.hpp"
#include "radio_state.hpp"
#include "log_file.hpp"
#include "utility.hpp"

namespace ui::external_app::frisk {

class FriskLogger {
   public:
    Optional<File::Error> append(const std::filesystem::path& filename) {
        return log_file.append(filename);
    }

    void log_raw_data(const std::string& data);

   private:
    LogFile log_file{};
};

class FriskView : public View {
   public:
    FriskView(NavigationView& nav);
    ~FriskView();

    void focus() override;
    std::string title() const override { return "Frisk"; };

   private:
    void on_data(uint8_t* data, uint16_t dataLen);

    NavigationView& nav_;
    RxRadioState radio_state_{};

    app_settings::SettingsManager settings_{
        "rx_frisk", app_settings::Mode::RX};
    int msgCounter;

    std::unique_ptr<FriskLogger> logger{};

    RFAmpField field_rf_amp{
        {13 * 8, UI_POS_Y(0)}};
    LNAGainField field_lna{
        {15 * 8, UI_POS_Y(0)}};
    VGAGainField field_vga{
        {18 * 8, UI_POS_Y(0)}};
    //Show/Set frequency
    RxFrequencyField field_frequency{
        {UI_POS_X(0), UI_POS_Y(0)},
        nav_
    };

        //Debug text
    Text text_debug{
        {UI_POS_X(0), UI_POS_Y(1), screen_width, 16},
        LanguageHelper::currentMessages[LANG_DEBUG]
    };

    //Show RSSI
    RSSI rssi{
        {   UI_POS_X(0), UI_POS_Y(4), 256, 32},
    };

    MessageHandlerRegistration message_handler_packet{
    Message::ID::FSKPacket,
    [this](Message* const p) {
        logger->log_raw_data("on pkt");
        const auto message = static_cast<const FSKRxPacketMessage*>(p);
        if (message && message->packet)
            this->on_data(message->packet->data, message->packet->dataLen);
    }};

};

}  // namespace ui::external_app::frisk

#endif
