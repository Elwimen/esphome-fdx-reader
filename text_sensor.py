import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor

from . import FDXReader

CONF_FDX_READER_ID = "fdx_reader_id"
CONF_LAST_TAG = "last_tag"
CONF_LAST_SCAN_TIME = "last_scan_time"
CONF_KNOWN_TAGS = "known_tags"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_FDX_READER_ID): cv.use_id(FDXReader),
        cv.Optional(CONF_LAST_TAG): text_sensor.text_sensor_schema(),
        cv.Optional(CONF_LAST_SCAN_TIME): text_sensor.text_sensor_schema(),
        cv.Optional(CONF_KNOWN_TAGS): text_sensor.text_sensor_schema(),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_FDX_READER_ID])

    if CONF_LAST_TAG in config:
        sens = await text_sensor.new_text_sensor(config[CONF_LAST_TAG])
        cg.add(parent.set_last_tag_sensor(sens))

    if CONF_LAST_SCAN_TIME in config:
        sens = await text_sensor.new_text_sensor(config[CONF_LAST_SCAN_TIME])
        cg.add(parent.set_last_scan_time_sensor(sens))

    if CONF_KNOWN_TAGS in config:
        sens = await text_sensor.new_text_sensor(config[CONF_KNOWN_TAGS])
        cg.add(parent.set_known_tags_sensor(sens))
