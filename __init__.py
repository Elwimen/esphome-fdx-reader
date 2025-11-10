import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import time, uart
from esphome.const import CONF_ID, CONF_TIME_ID

DEPENDENCIES = ["uart"]

fdx_reader_ns = cg.esphome_ns.namespace("fdx_reader")
FDXReader = fdx_reader_ns.class_("FDXReader", cg.Component, uart.UARTDevice)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(FDXReader),
            cv.Optional(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)


async def to_code(config):
    uart_component = await cg.get_variable(config["uart_id"])
    var = cg.new_Pvariable(config[CONF_ID], uart_component)
    await cg.register_component(var, config)

    if CONF_TIME_ID in config:
        time_id = await cg.get_variable(config[CONF_TIME_ID])
        cg.add(var.set_time(time_id))
