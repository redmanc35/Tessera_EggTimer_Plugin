"""Egg timer: the ESPHome side. The adjustment is a number entity of plugin.yaml, handed over here."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number, smart_display
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

egg_timer_ns = cg.esphome_ns.namespace("egg_timer")
EggTimer = egg_timer_ns.class_("EggTimer", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(EggTimer),
        cv.Required("adjust"): cv.use_id(number.Number),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_adjust(await cg.get_variable(config["adjust"])))
