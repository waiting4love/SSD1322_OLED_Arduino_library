#ifndef SSD1322_HW_DRIVER_H
#define SSD1322_HW_DRIVER_H

#include <stdint.h>
#include <string>

struct SSD1322_PinConfig
{
    const char *spi_device = "/dev/spidev0.0";
    uint32_t spi_speed_hz = 10000000;
    unsigned int dc_pin = 24;
    int reset_pin = -1;
    int cs_pin = -1;
    const char *gpio_chip = "/dev/gpiochip0";
};

class SSD1322_HW_DRIVER
{
private:
    SSD1322_PinConfig _config;
    int _spi_fd = -1;
    struct gpiod_chip *_gpio_chip = nullptr;
    struct gpiod_line_request *_gpio_req = nullptr;

    void _gpio_set(unsigned int offset, int value);

public:
    SSD1322_HW_DRIVER(const SSD1322_PinConfig &config);
    ~SSD1322_HW_DRIVER();

    bool init();
    void cleanup();

    void SSD1322_HW_drive_CS_low();
    void SSD1322_HW_drive_CS_high();
    void SSD1322_HW_drive_DC_low();
    void SSD1322_HW_drive_DC_high();
    void SSD1322_HW_drive_RESET_low();
    void SSD1322_HW_drive_RESET_high();
    void SSD1322_HW_SPI_send_byte(uint8_t byte_to_transmit);
    void SSD1322_HW_SPI_send_array(uint8_t *array_to_transmit, uint32_t array_size);
    void SSD1322_HW_msDelay(uint32_t milliseconds);
};

#endif /* SSD1322_HW_DRIVER_H */
