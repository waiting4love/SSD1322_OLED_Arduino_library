#ifndef SSD1322_H
#define SSD1322_H

#include "SSD1322_API.h"
#include "SSD1322_GFX.h"
#include "SSD1322_HW_Driver.h"

class SSD1322
{
public:
    SSD1322(const SSD1322_PinConfig &pin_config, int OLED_HEIGHT_SIZE, int OLED_WIDTH_SIZE);

    bool init();
    void cleanup();

    SSD1322_HW_DRIVER driver;
    SSD1322_API api;
    SSD1322_GFX gfx;
};

#endif /* SSD1322_H */
