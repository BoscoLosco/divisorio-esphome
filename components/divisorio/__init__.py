"""Divisorio a listelli motorizzati - componente ESPHome.

Motore animazioni + pagina web 3D + bus servo Feetech SCS (serie SC, es. SCS0009).
Con simulate: true non serve nessun servo: gli angoli vengono solo calcolati e
mostrati nella pagina. Con simulate: false e uart_id i servo si muovono davvero.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID, CONF_UART_ID

DEPENDENCIES = ["web_server_base"]
AUTO_LOAD = ["web_server_base", "uart"]
CODEOWNERS = []

CONF_NUM_SLATS = "num_slats"
CONF_SIMULATE = "simulate"
CONF_MAX_SPEED = "max_speed"
CONF_UPDATE_HZ = "update_hz"
CONF_FIRST_ID = "first_id"
CONF_ZERO_POSITION = "zero_position"
CONF_DEGREES_PER_STEP = "degrees_per_step"
CONF_INVERT = "invert"
CONF_MAX_TORQUE = "max_torque"
CONF_OBSTRUCTION = "obstruction_degrees"

divisorio_ns = cg.esphome_ns.namespace("divisorio")
Divisorio = divisorio_ns.class_("Divisorio", cg.Component, uart.UARTDevice)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(Divisorio),
        cv.Optional(CONF_UART_ID): cv.use_id(uart.UARTComponent),
        cv.Optional(CONF_NUM_SLATS, default=24): cv.int_range(min=1, max=48),
        cv.Optional(CONF_SIMULATE, default=True): cv.boolean,
        # velocita' massima di rotazione in gradi/secondo (servo reale ~60)
        cv.Optional(CONF_MAX_SPEED, default=60.0): cv.float_range(min=5.0, max=400.0),
        cv.Optional(CONF_UPDATE_HZ, default=50): cv.int_range(min=5, max=100),
        # ---- bus servo ----
        cv.Optional(CONF_FIRST_ID, default=1): cv.int_range(min=0, max=253),   # listello 1 = questo ID
        cv.Optional(CONF_ZERO_POSITION, default=358): cv.int_range(min=0, max=1023),  # posizione a 0 gradi
        cv.Optional(CONF_DEGREES_PER_STEP, default=0.293): cv.float_range(min=0.05, max=1.0),
        cv.Optional(CONF_INVERT, default=False): cv.boolean,
        cv.Optional(CONF_MAX_TORQUE, default=300): cv.int_range(min=50, max=1000),  # permille
        cv.Optional(CONF_OBSTRUCTION, default=15.0): cv.float_range(min=3.0, max=60.0),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_num_slats(config[CONF_NUM_SLATS]))
    cg.add(var.set_simulate(config[CONF_SIMULATE]))
    cg.add(var.set_max_speed(config[CONF_MAX_SPEED]))
    cg.add(var.set_update_hz(config[CONF_UPDATE_HZ]))
    cg.add(var.set_first_id(config[CONF_FIRST_ID]))
    cg.add(var.set_zero_position(config[CONF_ZERO_POSITION]))
    cg.add(var.set_degrees_per_step(config[CONF_DEGREES_PER_STEP]))
    cg.add(var.set_invert(config[CONF_INVERT]))
    cg.add(var.set_max_torque(config[CONF_MAX_TORQUE]))
    cg.add(var.set_obstruction_degrees(config[CONF_OBSTRUCTION]))
    if CONF_UART_ID in config:
        parent = await cg.get_variable(config[CONF_UART_ID])
        cg.add(var.set_uart_parent(parent))
        cg.add(var.set_has_bus(True))
