# ESPHome component for Eurgeen dehumidifiers

External ESPHome component for air dehumidifiers made by [Eurgeen (Zhejiang Oulun Electric Co., Ltd.)](https://www.oulungroup.com/). These dehumidifiers are also known under such brands as Oulun, Songjing, Neoline, NeoClima, and others. However, since Eurgeen dehumidifiers primarily use Tuya MCU protocol, this component will also work with dehumidifiers from other manufacturers that also use this protocol.

Component allows you to control the air dehumidifier from Home Assistant. It works by using UART interface between Wi-Fi module and main board, and in this scheme ESP8266 or ESP32 are used as replacement for Wi-Fi module (even if your unit does not have such module out of the box).

## Wiring scheme

First, look for the 4-pin Wi-Fi connector on the front or main PCB. Connecting it is quite simple. Next, measure the voltage between the RX and GND pins on the board: if it is +3.3V, you can skip the logic level converter and simply connect the ESP pins directly to the pins on the board. Otherwise, if the voltage is +5V, you should definitely use a logic level converter from +5V to +3.3V to avoid damaging the ESP microcontroller. Apparently, Eurgeen dehumidifiers primarily use a +5V logic level, so you should use a logic level converter in conjunction with the ESP microcontroller.

Next, use this scheme to connect all the necessary pins:

- UART RX pin (ESP) -> TX pin (dehumidifier)
- UART TX pin (ESP) -> RX pin (dehumidifier)
- GND (ESP) -> GND (dehumidifier)
- +5V (dehumidifier) -> VCC/Vin (assuming that you're using ESP board like NodeMCU or Wemos which has on-board voltage regulator, otherwise you should manually use voltage regulator to get +3.3V for ESP)

## Usage

You need to add several sections to your ESPHome device configuration YAML file. The first section will make able to use this component in your configuration:

```yaml
external_components:
  - source: github://SNMetamorph/esphome-eurgeen-dehumidifier@master
    components: [ eurgeen_dehumidifier ]
    refresh: 0s
```

The second section is configuration of UART interface. This is physical layer for communicating between dehumidifier and ESPHome device:

```yaml
uart:
  # ATTENTION! Use GPIO4 (D2) and GPIO5 (D1) as the TX and RX for NodeMCU-like boards.
  # If you decided to flash ESPHome firmware to built-in Wi-Fi module, it's up to you to determine correct GPIO pinout.
  tx_pin: D2
  rx_pin: D1
  baud_rate: 9600
  data_bits: 8
  parity: NONE
  stop_bits: 1
```

The third section is Tuya component: it is necessary because Eurgeen dehumidifiers use Tuya MCU protocol.

```yaml
# Attach Tuya component
tuya:
  id: tuya_mcu
  time_id: tuya_time

# Tuya MCUs require time synchronization for proper operation
time:
  - platform: sntp
    id: tuya_time
```

The fourth section is definition of your dehumidifier itself. Here, you should specify the model name, known Tuya datapoints and so on. You can see available datapoints list in device logs, and later manually determine datapoints purpose through trial and error, or refer to the existing YAML configuration examples available in this repository.

```yaml
climate:
  - platform: eurgeen_dehumidifier
    name: "Your dehumidifier model"
    power_datapoint: 1
    target_humidity_datapoint: 2
    current_humidity_datapoint: 6
    current_temperature_datapoint: 7
    fan_speed_datapoint: 4
    presets_enum_datapoint: 5
    presets:
      - name: "Dry Clothes"
        value: 0
      - name: "Auto"
        value: 1
      - name: "Night"
        value: 2
```

## Tested air dehumidifiers

Feel free to share your experience in repository issues or submit pull requests to make this list more completed.

### Supported

| *Brand*      | *Model name*      | *OEM model name*
|--------------|-------------------|--------------------------------------------------------
| Neoline      | NDL-08L           | Unidentified
