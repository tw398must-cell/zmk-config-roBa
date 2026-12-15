/*
 * Scroll invert: a behavior toggles a flag, and an input processor reverses
 * wheel events while the flag is set.
 */

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/sys/atomic.h>
#include <drivers/behavior.h>
#include <drivers/input_processor.h>

static atomic_t inverted;

/* Behavior: &scroll_invert */

#define DT_DRV_COMPAT zmk_behavior_scroll_invert

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                     struct zmk_behavior_binding_event event) {
    atomic_xor(&inverted, 1);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_keymap_binding_released(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

/* The trackball, and thus the input processor, lives on the central half. */
static const struct behavior_driver_api behavior_scroll_invert_api = {
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
};

#define BEHAVIOR_SCROLL_INVERT_INST(n)                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_scroll_invert_api);

DT_INST_FOREACH_STATUS_OKAY(BEHAVIOR_SCROLL_INVERT_INST)

/* Input processor: &scroll_invert_processor */

#undef DT_DRV_COMPAT
#define DT_DRV_COMPAT zmk_input_processor_scroll_invert

static bool is_wheel_event(const struct input_event *event) {
    return event->type == INPUT_EV_REL &&
           (event->code == INPUT_REL_WHEEL || event->code == INPUT_REL_HWHEEL);
}

static int scroll_invert_handle_event(const struct device *dev, struct input_event *event,
                                      uint32_t param1, uint32_t param2,
                                      struct zmk_input_processor_state *state) {
    if (atomic_get(&inverted) && is_wheel_event(event)) {
        event->value = -event->value;
    }

    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api input_processor_scroll_invert_api = {
    .handle_event = scroll_invert_handle_event,
};

#define INPUT_PROCESSOR_SCROLL_INVERT_INST(n)                                                      \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                  \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                                     \
                          &input_processor_scroll_invert_api);

DT_INST_FOREACH_STATUS_OKAY(INPUT_PROCESSOR_SCROLL_INVERT_INST)
