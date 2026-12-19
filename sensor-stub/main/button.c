#include "button.h"

#include <stddef.h>

#include "esp_err.h"
#include "button_gpio.h"
#include "iot_button.h"

#define BUTTON_GPIO 9

static volatile bool s_clicked;
static volatile bool s_long_pressed;

static void on_single_click(void *button_handle, void *usr_data)
{
    (void)button_handle;
    (void)usr_data;

    s_clicked = true;
}

static void on_long_press(void *button_handle, void *usr_data)
{
    (void)button_handle;
    (void)usr_data;

    s_long_pressed = true;
}

void Button_init(void)
{
    const button_config_t button_cfg = {0};
    const button_gpio_config_t gpio_cfg = {
        .gpio_num = BUTTON_GPIO};
    button_handle_t handle = NULL;

    ESP_ERROR_CHECK(iot_button_new_gpio_device(&button_cfg, &gpio_cfg, &handle));
    ESP_ERROR_CHECK(iot_button_register_cb(handle, BUTTON_SINGLE_CLICK, NULL,
                                           on_single_click, NULL));
    ESP_ERROR_CHECK(iot_button_register_cb(handle, BUTTON_LONG_PRESS_START, NULL,
                                           on_long_press, NULL));
}

bool Button_take_toggle(void)
{
    if (!s_clicked)
    {
        return false;
    }
    s_clicked = false;
    return true;
}

bool Button_take_long_press(void)
{
    if (!s_long_pressed)
    {
        return false;
    }
    s_long_pressed = false;
    return true;
}
