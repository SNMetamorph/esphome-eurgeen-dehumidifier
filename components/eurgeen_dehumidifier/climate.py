import esphome.codegen as cg
import esphome.config_validation as cv

from esphome.components import climate, tuya
from esphome.const import (
    CONF_ID,
    CONF_NAME, 
    CONF_VALUE
)

CODEOWNERS = ["@SNMetamorph"]
DEPENDENCIES = ["tuya", "climate"]

CONF_TUYA_ID = "tuya_id"
CONF_PRESETS = "presets"
CONF_PRESETS_ENUM_DATAPOINT = "presets_enum_datapoint"
CONF_POWER_DATAPOINT = "power_datapoint"
CONF_FAN_SPEED_DATAPOINT = "fan_speed_datapoint"
CONF_TARGET_HUMIDITY_DATAPOINT = "target_humidity_datapoint"
CONF_CURRENT_HUMIDITY_DATAPOINT = "current_humidity_datapoint"
CONF_CURRENT_TEMPERATURE_DATAPOINT = "current_temperature_datapoint"

eurgeen_dehumidifier_ns = cg.esphome_ns.namespace("eurgeen_dehumidifier")
EurgeenDehumidifier = eurgeen_dehumidifier_ns.class_(
    "EurgeenDehumidifier", climate.Climate, cg.Component
)

PRESET_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_NAME): cv.string,
        cv.Required(CONF_VALUE): cv.int_,
    }
)

CONFIG_SCHEMA = cv.All(
    climate.climate_schema(EurgeenDehumidifier).extend(
        {
            cv.GenerateID(CONF_TUYA_ID): cv.use_id(tuya.Tuya),
            cv.Required(CONF_POWER_DATAPOINT): cv.uint8_t,
            cv.Required(CONF_TARGET_HUMIDITY_DATAPOINT): cv.uint8_t,
            cv.Required(CONF_CURRENT_HUMIDITY_DATAPOINT): cv.uint8_t,
            cv.Optional(CONF_CURRENT_TEMPERATURE_DATAPOINT): cv.uint8_t,
            cv.Optional(CONF_FAN_SPEED_DATAPOINT): cv.uint8_t,
            cv.Optional(CONF_PRESETS_ENUM_DATAPOINT): cv.uint8_t,
            cv.Optional(CONF_PRESETS): cv.ensure_list(PRESET_SCHEMA),
        }
    ).extend(cv.COMPONENT_SCHEMA)
)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await climate.register_climate(var, config)

    tuya_parent = await cg.get_variable(config[CONF_TUYA_ID])
    cg.add(var.set_tuya_component(tuya_parent))
    cg.add(var.set_power_dpid(config[CONF_POWER_DATAPOINT]))
    cg.add(var.set_target_humidity_dpid(config[CONF_TARGET_HUMIDITY_DATAPOINT]))
    cg.add(var.set_current_humidity_dpid(config[CONF_CURRENT_HUMIDITY_DATAPOINT]))

    if CONF_CURRENT_TEMPERATURE_DATAPOINT in config:
        cg.add(var.set_current_temperature_dpid(config[CONF_CURRENT_TEMPERATURE_DATAPOINT]))

    if CONF_FAN_SPEED_DATAPOINT in config:
        cg.add(var.set_fan_speed_dpid(config[CONF_FAN_SPEED_DATAPOINT]))

    if CONF_PRESETS_ENUM_DATAPOINT in config and CONF_PRESETS in config:
        cg.add(var.set_presets_enum_dpid(config[CONF_PRESETS_ENUM_DATAPOINT]))
        for preset in config[CONF_PRESETS]:
            cg.add(var.add_custom_preset(preset[CONF_NAME], preset[CONF_VALUE]))
