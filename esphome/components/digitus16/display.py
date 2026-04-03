import esphome.codegen as cg
from esphome.components import display, spi
import esphome.config_validation as cv
from esphome.const import (
    CONF_BLUE,
    CONF_BRIGHTNESS,
    CONF_GREEN,
    CONF_ID,
    CONF_LAMBDA,
    CONF_RED,
)

CODEOWNERS = ["@rkost"]
DEPENDENCIES = ["spi"]

digitus16_ns = cg.esphome_ns.namespace("digitus16")
Digitus16Display = digitus16_ns.class_(
    "Digitus16Display", cg.PollingComponent, spi.SPIDevice
)
Digitus16DisplayRef = Digitus16Display.operator("ref")

CONF_NUM_DIGITS = "num_digits"
CONF_FG_COLOR = "fg_color"
CONF_BG_COLOR = "bg_color"
CONF_REVERSE = "reverse"

# Schema for an RGB color with components in the range 0–255.
COLOR_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_RED): cv.int_range(min=0, max=255),
        cv.Required(CONF_GREEN): cv.int_range(min=0, max=255),
        cv.Required(CONF_BLUE): cv.int_range(min=0, max=255),
    }
)

CONFIG_SCHEMA = (
    display.BASIC_DISPLAY_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(Digitus16Display),
            cv.Required(CONF_NUM_DIGITS): cv.int_range(min=1, max=255),
            cv.Optional(CONF_BRIGHTNESS, default=2): cv.int_range(min=0, max=31),
            # When true, SPI data is sent in reverse digit order so that logical
            # position 0 corresponds to the leftmost visible digit even when the
            # SK9822 chain enters from the right side of the display.
            cv.Optional(CONF_REVERSE, default=False): cv.boolean,
            cv.Optional(CONF_FG_COLOR): COLOR_SCHEMA,
            cv.Optional(CONF_BG_COLOR): COLOR_SCHEMA,
        }
    )
    # SK9822 LEDs use SPI with CLK + MOSI only; no chip-select line is needed.
    .extend(spi.spi_device_schema(cs_pin_required=False))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID], config[CONF_NUM_DIGITS])
    await spi.register_spi_device(var, config, write_only=True)
    await display.register_display(var, config)

    cg.add(var.set_brightness(config[CONF_BRIGHTNESS]))
    cg.add(var.set_reverse(config[CONF_REVERSE]))

    if fg := config.get(CONF_FG_COLOR):
        cg.add(var.set_fg_color(fg[CONF_RED], fg[CONF_GREEN], fg[CONF_BLUE]))

    if bg := config.get(CONF_BG_COLOR):
        cg.add(var.set_bg_color(bg[CONF_RED], bg[CONF_GREEN], bg[CONF_BLUE]))

    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(Digitus16DisplayRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))
