#include "SSD1322.h"

SSD1322::SSD1322(const SSD1322_PinConfig &pin_config, int OLED_HEIGHT_SIZE, int OLED_WIDTH_SIZE)
    : driver(pin_config), api(&driver), gfx(&api, OLED_HEIGHT_SIZE, OLED_WIDTH_SIZE) {}

bool SSD1322::init()
{
    return driver.init();
}

void SSD1322::cleanup()
{
    driver.cleanup();
}
