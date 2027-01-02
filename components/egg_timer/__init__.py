"""Egg timer: the ESPHome side. The adjustment and the timer it follows are entities of plugin.yaml, handed over here.

The chime is optional: parts/chime.yaml gives the speaker and its switch, and only then sounds/chime.wav is built in."""
from pathlib import Path

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number, smart_display, speaker, switch, text_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

egg_timer_ns = cg.esphome_ns.namespace("egg_timer")
CHIME = Path(__file__).parent / "sounds" / "chime.wav"
# What is heard of the followed timer.
HEARD = ["state", "transition", "duration", "finishes"]
EggTimer = egg_timer_ns.class_("EggTimer", cg.Component)



def check_chime(config):
    if "speaker" in config:
        smart_display.read_sound(CHIME)
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(EggTimer),
            cv.Required("adjust"): cv.use_id(number.Number),
            cv.Required("popup"): cv.use_id(switch.Switch),
            cv.Required("timer"): cv.entity_id,
            **{cv.Required(key): cv.use_id(text_sensor.TextSensor) for key in HEARD},
            cv.Inclusive("speaker", "chime"): cv.use_id(speaker.Speaker),
            cv.Inclusive("chime_on", "chime"): cv.use_id(switch.Switch),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    check_chime,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_adjust(await cg.get_variable(config["adjust"])))
    cg.add(var.set_popup(await cg.get_variable(config["popup"])))
    cg.add(var.set_followed(config["timer"]))
    for key in HEARD:
        cg.add(getattr(var, f"set_{key}")(await cg.get_variable(config[key])))
    if "speaker" in config:
        cg.add(var.set_speaker(await cg.get_variable(config["speaker"])))
        cg.add(var.set_chime_on(await cg.get_variable(config["chime_on"])))
        cg.add(var.set_chime(smart_display.sound(config[CONF_ID], "chime", CHIME)))
