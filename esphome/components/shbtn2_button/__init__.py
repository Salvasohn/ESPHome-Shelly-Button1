"""SHBTN-2 application component: STM32 session to Home Assistant entities."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, event, ota, sensor, text_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["esp8266", "api", "ota"]

ns = cg.esphome_ns.namespace("shbtn2_button")
Shbtn2Button = ns.class_("Shbtn2Button", cg.Component)

ENTITIES = {
    "event_id": event.Event,
    "external_power_id": binary_sensor.BinarySensor,
    "battery_level_id": sensor.Sensor,
    "version_id": text_sensor.TextSensor,
    "wake_reason_id": text_sensor.TextSensor,
}
TIMINGS = ("multipress", "longpress", "idle_off", "max_awake", "ack_timeout", "status_wait")
DEFAULTS = ("600ms", "800ms", "10s", "60s", "10s", "3s")

CONFIG_SCHEMA = cv.All(
    cv.Schema({
        cv.GenerateID(): cv.declare_id(Shbtn2Button),
        cv.Optional("stay_awake", default=False): cv.boolean,
        # Seconds from boot, for tuning the connection time.
        cv.Optional("wifi_time_id"): cv.use_id(sensor.Sensor),
        cv.Optional("api_time_id"): cv.use_id(sensor.Sensor),
        **{cv.Required(key): cv.use_id(kind) for key, kind in ENTITIES.items()},
        **{
            cv.Optional(key, default=value): cv.positive_time_period_milliseconds
            for key, value in zip(TIMINGS, DEFAULTS)
        },
    }).extend(cv.COMPONENT_SCHEMA),
    cv.only_with_arduino,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    ota.request_ota_state_listeners()  # Stay powered during updates.
    cg.add(var.set_stay_awake(config["stay_awake"]))
    for key in ("wifi_time_id", "api_time_id"):
        if key in config:
            cg.add(getattr(var, "set_" + key[:-3])(await cg.get_variable(config[key])))
    for key in ENTITIES:
        cg.add(getattr(var, "set_" + key[:-3])(await cg.get_variable(config[key])))
    cg.add(var.set_timings(*(config[key].total_milliseconds for key in TIMINGS)))
