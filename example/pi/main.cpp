#include <iostream>
#include <unistd.h>
#include "SSD1322.h"
#include <creeper.h>
#include <krecik.h>
#include <pat_i_mat.h>
#include <stars_4bpp.h>
#include <tom_and_jerry.h>
#include <FreeMono12pt7b.h>
#include <FreeSansOblique9pt7b.h>

#define OLED_WIDTH 256
#define OLED_HEIGHT 64

static SSD1322_PinConfig pin_config = {
    .spi_device = "/dev/spidev0.0",
    .spi_speed_hz = 10000000,
    .dc_pin = 24,
    .reset_pin = 25,
    .cs_pin = -1,
    .gpio_chip = "/dev/gpiochip0",
};

static uint8_t tx_buf[OLED_WIDTH * OLED_HEIGHT / 2];
static SSD1322 display(pin_config, OLED_HEIGHT, OLED_WIDTH);

void clearDisplayBuffer()
{
    display.gfx.fill_buffer(tx_buf, 0);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
}

void drawBasicShapes()
{
    display.gfx.fill_buffer(tx_buf, 0);

    display.gfx.draw_pixel(tx_buf, 10, 10, 1);
    display.gfx.draw_pixel(tx_buf, 15, 15, 5);
    display.gfx.draw_pixel(tx_buf, 20, 20, 9);
    display.gfx.draw_pixel(tx_buf, 25, 25, 15);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);

    display.gfx.draw_hline(tx_buf, 31, 20, 50, 10);
    display.gfx.draw_vline(tx_buf, 31, 0, 31, 10);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);

    display.gfx.draw_line(tx_buf, 40, 0, 80, 31, 12);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);

    display.gfx.draw_AA_line(tx_buf, 50, 0, 90, 31, 12);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);

    display.gfx.draw_circle(tx_buf, 180, 20, 20, 15);
    display.gfx.draw_rect(tx_buf, 100, 5, 120, 25, 15);
    display.gfx.draw_rect_filled(tx_buf, 124, 5, 144, 25, 8);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);
}

void displayBitmaps()
{
    display.gfx.fill_buffer(tx_buf, 0);

    display.gfx.draw_bitmap_8bpp(tx_buf, pat_i_mat, 0, 0, 64, 64);
    display.gfx.draw_bitmap_8bpp(tx_buf, krecik, 128, 0, 64, 64);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(5000000);

    display.gfx.fill_buffer(tx_buf, 0);
    display.gfx.draw_bitmap_4bpp(tx_buf, stars_4bpp, 0, 0, 256, 64);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(3000000);
}

void testDisplayModes()
{
    display.api.SSD1322_API_set_display_mode(SSD1322_MODE_INVERTED);
    usleep(2000000);
    display.api.SSD1322_API_set_display_mode(SSD1322_MODE_ON);
    usleep(1000000);
    display.api.SSD1322_API_set_display_mode(SSD1322_MODE_OFF);
    usleep(1000000);
    display.api.SSD1322_API_set_display_mode(SSD1322_MODE_NORMAL);
    usleep(500000);
}

void setCustomGrayscale()
{
    uint8_t grayscale_tab[16] = {0, 5, 10, 15, 20, 25, 30, 35, 145, 150, 155, 160, 165, 170, 175, 180};
    display.api.SSD1322_API_custom_grayscale(grayscale_tab);
    usleep(2000000);
    display.api.SSD1322_API_default_grayscale();
    usleep(2000000);
}

void testSleepMode()
{
    display.api.SSD1322_API_sleep_on();
    usleep(1000000);
    display.api.SSD1322_API_sleep_off();
}

void displayText()
{
    display.gfx.fill_buffer(tx_buf, 0);

    display.gfx.select_font(&FreeMono12pt7b);
    display.gfx.draw_text(tx_buf, "Lorem ipsum", 10, 20, 15);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);

    display.gfx.select_font(&FreeSansOblique9pt7b);
    display.gfx.draw_text(tx_buf, "dolor sit amet", 10, 45, 15);
    display.gfx.send_buffer_to_OLED(tx_buf, 0, 0);
    usleep(2000000);
}

int main()
{
    if (!display.init())
    {
        std::cerr << "Failed to initialize display hardware" << std::endl;
        return 1;
    }

    display.api.SSD1322_API_init();
    display.gfx.set_buffer_size(256, 64);
    clearDisplayBuffer();

    drawBasicShapes();
    clearDisplayBuffer();

    displayBitmaps();
    clearDisplayBuffer();

    testDisplayModes();
    clearDisplayBuffer();

    setCustomGrayscale();
    clearDisplayBuffer();

    testSleepMode();
    clearDisplayBuffer();

    displayText();
    clearDisplayBuffer();

    display.api.SSD1322_API_sleep_on();
    display.cleanup();

    std::cout << "Demo completed." << std::endl;
    return 0;
}
