#pragma once
#include "fixed_map.h"
#include "esphome/core/component.h"
#include "esphome/components/climate/climate.h"
#include "esphome/components/tuya/tuya.h"

namespace esphome::eurgeen_dehumidifier {

class EurgeenDehumidifier : public climate::Climate, public Component {
public:
    enum class FanSpeed : uint8_t
    {
        Low = 0,
        High = 1
    };

    static constexpr const char *TAG = "eurgeen_dehumidifier";
    static constexpr float MIN_VALID_TEMPERATURE = 5.0f;
    static constexpr float MAX_VALID_TEMPERATURE = 39.0f;

    EurgeenDehumidifier();
    void setup() override;
    void dump_config() override;

    void set_tuya_component(tuya::Tuya *component) { this->m_tuya_component = component; }
    void set_power_dpid(uint8_t dpid) { this->m_power_dpid = dpid; }
    void set_target_humidity_dpid(uint8_t dpid) { this->m_target_humidity_dpid = dpid; }
    void set_current_humidity_dpid(uint8_t dpid) { this->m_current_humidity_dpid = dpid; }
    void set_current_temperature_dpid(uint8_t dpid) { this->m_current_temperature_dpid = dpid; }
    void set_fan_speed_dpid(uint8_t dpid) { this->m_fan_speed_dpid = dpid; }
    void set_presets_enum_dpid(uint8_t dpid) { this->m_presets_enum_dpid = dpid; }
    void add_custom_preset(const char *name, uint8_t dpid);

protected:
    optional<FanSpeed> get_mapped_fan_speed(climate::ClimateFanMode fan_mode) const;
    optional<climate::ClimateFanMode> get_mapped_climate_fan_mode(FanSpeed fan_speed) const;
    optional<StringRef> find_preset_name(uint8_t datapoint_value) const;
    void control(const climate::ClimateCall &call) override;
    climate::ClimateTraits traits() override;

    tuya::Tuya *m_tuya_component;
    uint8_t m_power_dpid;
    uint8_t m_target_humidity_dpid;
    uint8_t m_current_humidity_dpid;
    optional<uint8_t> m_current_temperature_dpid;
    optional<uint8_t> m_presets_enum_dpid;
    optional<uint8_t> m_fan_speed_dpid;
    FixedMap<StringRef, uint8_t, 8> m_presets_mapping;
};

} // esphome::eurgeen_dehumidifier
