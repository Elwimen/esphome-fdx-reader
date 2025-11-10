import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor

from . import FDXReader

CONF_FDX_READER_ID = "fdx_reader_id"
CONF_TOTAL_SCANS = "total_scans"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_FDX_READER_ID): cv.use_id(FDXReader),
        cv.Optional(CONF_TOTAL_SCANS): sensor.sensor_schema(
            accuracy_decimals=0,
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_FDX_READER_ID])

    if CONF_TOTAL_SCANS in config:
        sens = await sensor.new_sensor(config[CONF_TOTAL_SCANS])
        cg.add(parent.set_total_scans_sensor(sens))
