import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor

from . import FDXReader

CONF_FDX_READER_ID = "fdx_reader_id"
CONF_TAG_DETECTED = "tag_detected"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_FDX_READER_ID): cv.use_id(FDXReader),
        cv.Optional(CONF_TAG_DETECTED): binary_sensor.binary_sensor_schema(),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_FDX_READER_ID])

    if CONF_TAG_DETECTED in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_TAG_DETECTED])
        cg.add(parent.set_tag_detected_sensor(sens))
