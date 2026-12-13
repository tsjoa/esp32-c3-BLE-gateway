import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.components import tuya_ble_node

DEPENDENCIES = ["tuya_ble_node"]

CONF_DP_ID = "dp_id"
CONF_OPTIONS = "options"
CONF_ALL_DATAPOINTS = "all_datapoints"


def _validate(config):
    has_dp = CONF_DP_ID in config
    if has_dp == config[CONF_ALL_DATAPOINTS]:
        raise cv.Invalid("Give either dp_id, or all_datapoints: true")
    if config[CONF_ALL_DATAPOINTS] and config[CONF_OPTIONS]:
        raise cv.Invalid("options only applies with dp_id")
    return config


# Either one DP shown as text (an enum, with `options` naming each index),
# or `all_datapoints: true`: every DP the device has reported, as
# "id=type:value" pairs.
CONFIG_SCHEMA = cv.All(
    text_sensor.text_sensor_schema()
    .extend(
        {
            cv.Optional(CONF_DP_ID): cv.int_range(min=1, max=255),
            cv.Optional(CONF_OPTIONS, default=[]): cv.ensure_list(cv.string),
            cv.Optional(CONF_ALL_DATAPOINTS, default=False): cv.boolean,
        }
    )
    .extend(tuya_ble_node.TUYA_BLE_NODE_SCHEMA),
    _validate,
)


async def to_code(config):
    sens = await text_sensor.new_text_sensor(config)
    node = await cg.get_variable(config[tuya_ble_node.CONF_TUYA_BLE_NODE_ID])
    if config[CONF_ALL_DATAPOINTS]:
        cg.add(node.set_dp_dump_sensor(sens))
    else:
        cg.add(node.add_dp_text(config[CONF_DP_ID], config[CONF_OPTIONS], sens))
