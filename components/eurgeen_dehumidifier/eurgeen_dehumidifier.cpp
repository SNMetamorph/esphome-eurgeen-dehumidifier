#include "eurgeen_dehumidifier.h"
#include "esphome/core/log.h"
#include "esphome/core/version.h"
#include "esphome/core/macros.h"
#include <vector>

#if ESPHOME_VERSION_CODE < VERSION_CODE(2025, 11, 0)
static_assert(false, "Minimal supported ESPHome version is 2025.11.0");
#endif

namespace esphome::eurgeen_dehumidifier {

EurgeenDehumidifier::EurgeenDehumidifier() :
    m_tuya_component(nullptr),
    m_power_dpid(0),
    m_target_humidity_dpid(0),
    m_current_humidity_dpid(0)
{
}

void EurgeenDehumidifier::setup()
{
    if (!m_tuya_component) 
    {
        ESP_LOGE(TAG, "Tuya component is not set!");
        return;
    }

    m_tuya_component->register_listener(m_power_dpid, [this](const tuya::TuyaDatapoint &dp) {
        this->mode = dp.value_bool ? climate::CLIMATE_MODE_DRY : climate::CLIMATE_MODE_OFF;
        publish_state();
    });

    m_tuya_component->register_listener(m_target_humidity_dpid, [this](const tuya::TuyaDatapoint &dp) {
        this->target_humidity = dp.value_int;
        publish_state();
    });

    m_tuya_component->register_listener(m_current_humidity_dpid, [this](const tuya::TuyaDatapoint &dp) {
        this->current_humidity = dp.value_int;
        publish_state();
    });

    if (m_current_temperature_dpid.has_value())
    {
        m_tuya_component->register_listener(*m_current_temperature_dpid, [this](const tuya::TuyaDatapoint &dp) {
            this->current_temperature = dp.value_int;
            publish_state();
        });
    }

    if (m_fan_speed_dpid.has_value())
    {
        m_tuya_component->register_listener(*m_fan_speed_dpid, [this](const tuya::TuyaDatapoint &dp) {
            this->fan_mode = get_mapped_climate_fan_mode(static_cast<FanSpeed>(dp.value_enum));
            publish_state();
        });
    }

    if (m_presets_enum_dpid.has_value())
    {
        m_tuya_component->register_listener(*m_presets_enum_dpid, [this](const tuya::TuyaDatapoint &dp) {
            auto preset = find_preset_name(dp.value_enum);
            if (preset.has_value())
            {        
                set_custom_preset_(*preset);
                publish_state();
            }
            else {
                ESP_LOGW(TAG, "Unknown preset ID was reported, ignoring");
            }
        });

        std::vector<const char*> custom_presets;
        for (const auto &pair : m_presets_mapping) {
            custom_presets.push_back(pair.key.c_str());
        }
        set_supported_custom_presets(custom_presets);
    }
}

void EurgeenDehumidifier::control(const climate::ClimateCall &call)
{
    if (call.get_mode().has_value()) 
    {
        climate::ClimateMode new_mode = *call.get_mode();
        bool power_state = (new_mode != climate::CLIMATE_MODE_OFF);
        m_tuya_component->set_boolean_datapoint_value(m_power_dpid, power_state);
    }

    if (call.get_target_humidity().has_value()) 
    {
        int target = static_cast<int>(*call.get_target_humidity());
        m_tuya_component->set_integer_datapoint_value(m_target_humidity_dpid, target);
    }

    if (m_fan_speed_dpid.has_value() && call.get_fan_mode().has_value())
    {
        optional<FanSpeed> fan_mode = get_mapped_fan_speed(*call.get_fan_mode());
        m_tuya_component->set_enum_datapoint_value(*m_fan_speed_dpid, static_cast<uint8_t>(*fan_mode));
    }

    if (m_presets_enum_dpid.has_value() && call.has_custom_preset())
    {
        auto preset_value = m_presets_mapping.get(call.get_custom_preset());
        if (preset_value.has_value()) {
            m_tuya_component->set_enum_datapoint_value(*m_presets_enum_dpid, *preset_value);
        }
        else {
            ESP_LOGW(TAG, "Unknown preset name was requested, ignoring");
        }
    }
}

climate::ClimateTraits EurgeenDehumidifier::traits() 
{
    auto traits = climate::ClimateTraits();
    auto features = climate::CLIMATE_SUPPORTS_CURRENT_HUMIDITY | 
                    climate::CLIMATE_SUPPORTS_TARGET_HUMIDITY;

    traits.set_visual_min_temperature(MIN_VALID_TEMPERATURE);
    traits.set_visual_max_temperature(MAX_VALID_TEMPERATURE);

    if (m_current_temperature_dpid.has_value()) {
        features |= climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE;
    }

    traits.add_feature_flags(features);
    traits.set_supported_fan_modes({ climate::CLIMATE_FAN_LOW, climate::CLIMATE_FAN_HIGH });
    traits.set_supported_modes({ climate::CLIMATE_MODE_OFF, climate::CLIMATE_MODE_DRY });
    return traits;
}

void EurgeenDehumidifier::add_custom_preset(const char *name, uint8_t dpid)
{
    m_presets_mapping.insert(StringRef(name), dpid);
}

optional<climate::ClimateFanMode> EurgeenDehumidifier::get_mapped_climate_fan_mode(FanSpeed fan_speed) const
{
    switch (fan_speed)
    {
        case FanSpeed::Low: return climate::CLIMATE_FAN_LOW;
        case FanSpeed::High: return climate::CLIMATE_FAN_HIGH;
        default: return nullopt;
    }
}

optional<EurgeenDehumidifier::FanSpeed> EurgeenDehumidifier::get_mapped_fan_speed(climate::ClimateFanMode fan_mode) const
{
    switch (fan_mode)
    {
        case climate::CLIMATE_FAN_LOW: return FanSpeed::Low;
        case climate::CLIMATE_FAN_HIGH: return FanSpeed::High;
        default: return nullopt; 
    }
}

optional<StringRef> EurgeenDehumidifier::find_preset_name(uint8_t datapoint_value) const
{
    for (const auto &pair : m_presets_mapping) 
    {
        if (pair.value == datapoint_value) {
            return pair.key;
        }
    }
    return nullopt;
}

void EurgeenDehumidifier::dump_config()
{
    ESP_LOGCONFIG(TAG, "Eurgeen Dehumidifier Component:");
    ESP_LOGCONFIG(TAG, "  Datapoints:");
    ESP_LOGCONFIG(TAG, "    Power: %u", m_power_dpid);
    ESP_LOGCONFIG(TAG, "    Target Humidity: %u", m_target_humidity_dpid);
    ESP_LOGCONFIG(TAG, "    Current Humidity: %u", m_current_humidity_dpid);

    if (m_current_temperature_dpid.has_value()) {
        ESP_LOGCONFIG(TAG, "    Current Temperature: %u", *m_current_temperature_dpid);
    }
    if (m_presets_enum_dpid.has_value()) {
        ESP_LOGCONFIG(TAG, "    Work Presets: %u", *m_presets_enum_dpid);
    }
    if (m_fan_speed_dpid.has_value()) {
        ESP_LOGCONFIG(TAG, "    Fan Speed: %u", *m_fan_speed_dpid);
    }

    ESP_LOGCONFIG(TAG, "  Presets:");
    for (const auto &pair : m_presets_mapping) 
    {
        ESP_LOGCONFIG(TAG, "    %s : %u", pair.key.c_str(), pair.value);
    }

    ESP_LOGCONFIG(TAG, "  State:");
    ESP_LOGCONFIG(TAG, "    Current Humidity: %f", this->current_humidity);
    ESP_LOGCONFIG(TAG, "    Target Humidity: %f", this->target_humidity);
    if (m_current_temperature_dpid.has_value()) {
        ESP_LOGCONFIG(TAG, "    Current Temperature: %f", this->current_temperature);
    }

    dump_traits_(TAG);
}

} // esphome::eurgeen_dehumidifier
