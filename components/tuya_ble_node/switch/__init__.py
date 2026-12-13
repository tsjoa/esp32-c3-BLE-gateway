import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import switch
from esphome.components import tuya_ble_node
from esphome.const import CONF_ID

from .. import tuya_ble_node_ns

DEPENDENCIES = ["tuya_ble_node"]

TuyaBLESwitch = tuya_ble_node_ns.class_(
    "TuyaBLESwitch", switch.Switch, cg.Component
)

CONF_DP_ID = "dp_id"
CONF_RUN_TIME_NUMBER = "run_time_number"

TuyaBLENumber = tuya_ble_node_ns.class_("TuyaBLENumber")

CONFIG_SCHEMA = cv.All(
    switch.switch_schema(TuyaBLESwitch).extend(
        {
            cv.Required(CONF_DP_ID): cv.int_range(min=1, max=255),
            cv.Optional(CONF_RUN_TIME_NUMBER): cv.use_id(TuyaBLENumber),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(tuya_ble_node.TUYA_BLE_NODE_SCHEMA)
)


async def to_code(config):
    var = await switch.new_switch(config)
    await cg.register_component(var, config)

    cg.add(var.set_dp_id(config[CONF_DP_ID]))
    if CONF_RUN_TIME_NUMBER in config:
        run_time = await cg.get_variable(config[CONF_RUN_TIME_NUMBER])
        cg.add(var.set_run_time_number(run_time))

    parent = await cg.get_variable(config[tuya_ble_node.CONF_TUYA_BLE_NODE_ID])
    cg.add(var.register_node(parent))
