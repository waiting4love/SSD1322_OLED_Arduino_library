#include "SSD1322_HW_Driver.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <gpiod.h>
#include <cstring>
#include <cstdio>

SSD1322_HW_DRIVER::SSD1322_HW_DRIVER(const SSD1322_PinConfig &config)
    : _config(config) {}

SSD1322_HW_DRIVER::~SSD1322_HW_DRIVER()
{
    cleanup();
}

bool SSD1322_HW_DRIVER::init()
{
    _spi_fd = open(_config.spi_device, O_RDWR);
    if (_spi_fd < 0)
    {
        perror("Failed to open SPI device");
        return false;
    }

    uint8_t mode = SPI_MODE_0;
    uint8_t bits = 8;
    if (ioctl(_spi_fd, SPI_IOC_WR_MODE, &mode) < 0)
    {
        perror("SPI set mode failed");
        return false;
    }
    if (ioctl(_spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0)
    {
        perror("SPI set bits per word failed");
        return false;
    }
    if (ioctl(_spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &_config.spi_speed_hz) < 0)
    {
        perror("SPI set speed failed");
        return false;
    }

    _gpio_chip = gpiod_chip_open(_config.gpio_chip);
    if (!_gpio_chip)
    {
        perror("Failed to open GPIO chip");
        return false;
    }

    struct gpiod_request_config *req_cfg = gpiod_request_config_new();
    struct gpiod_line_config *line_cfg = gpiod_line_config_new();
    struct gpiod_line_settings *settings = gpiod_line_settings_new();

    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_ACTIVE);

    unsigned int offsets[3];
    unsigned int num_pins = 0;

    offsets[num_pins++] = _config.dc_pin;
    if (_config.reset_pin >= 0)
    {
        offsets[num_pins++] = static_cast<unsigned int>(_config.reset_pin);
    }
    if (_config.cs_pin >= 0)
    {
        offsets[num_pins++] = static_cast<unsigned int>(_config.cs_pin);
    }

    if (gpiod_line_config_add_line_settings(line_cfg, offsets, num_pins, settings) < 0)
    {
        perror("Failed to add GPIO line settings");
        gpiod_line_settings_free(settings);
        gpiod_line_config_free(line_cfg);
        gpiod_request_config_free(req_cfg);
        return false;
    }

    _gpio_req = gpiod_chip_request_lines(_gpio_chip, req_cfg, line_cfg);
    if (!_gpio_req)
    {
        perror("Failed to request GPIO lines");
        gpiod_line_settings_free(settings);
        gpiod_line_config_free(line_cfg);
        gpiod_request_config_free(req_cfg);
        return false;
    }

    gpiod_line_settings_free(settings);
    gpiod_line_config_free(line_cfg);
    gpiod_request_config_free(req_cfg);

    return true;
}

void SSD1322_HW_DRIVER::cleanup()
{
    if (_spi_fd >= 0)
    {
        close(_spi_fd);
        _spi_fd = -1;
    }
    if (_gpio_req)
    {
        gpiod_line_request_release(_gpio_req);
        _gpio_req = nullptr;
    }
    if (_gpio_chip)
    {
        gpiod_chip_close(_gpio_chip);
        _gpio_chip = nullptr;
    }
}

void SSD1322_HW_DRIVER::_gpio_set(unsigned int offset, int value)
{
    gpiod_line_request_set_value(_gpio_req, offset,
                                 value ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE);
}

void SSD1322_HW_DRIVER::SSD1322_HW_drive_CS_low()
{
    if (_config.cs_pin >= 0)
    {
        _gpio_set(static_cast<unsigned int>(_config.cs_pin), 0);
    }
}

void SSD1322_HW_DRIVER::SSD1322_HW_drive_CS_high()
{
    if (_config.cs_pin >= 0)
    {
        _gpio_set(static_cast<unsigned int>(_config.cs_pin), 1);
    }
}

void SSD1322_HW_DRIVER::SSD1322_HW_drive_DC_low()
{
    _gpio_set(_config.dc_pin, 0);
}

void SSD1322_HW_DRIVER::SSD1322_HW_drive_DC_high()
{
    _gpio_set(_config.dc_pin, 1);
}

void SSD1322_HW_DRIVER::SSD1322_HW_drive_RESET_low()
{
    if (_config.reset_pin >= 0)
    {
        _gpio_set(static_cast<unsigned int>(_config.reset_pin), 0);
    }
}

void SSD1322_HW_DRIVER::SSD1322_HW_drive_RESET_high()
{
    if (_config.reset_pin >= 0)
    {
        _gpio_set(static_cast<unsigned int>(_config.reset_pin), 1);
    }
}

void SSD1322_HW_DRIVER::SSD1322_HW_SPI_send_byte(uint8_t byte_to_transmit)
{
    struct spi_ioc_transfer tr;
    memset(&tr, 0, sizeof(tr));
    tr.tx_buf = reinterpret_cast<unsigned long>(&byte_to_transmit);
    tr.len = 1;
    tr.speed_hz = _config.spi_speed_hz;
    tr.bits_per_word = 8;

    if (ioctl(_spi_fd, SPI_IOC_MESSAGE(1), &tr) < 0)
    {
        perror("SPI write byte failed");
    }
}

void SSD1322_HW_DRIVER::SSD1322_HW_SPI_send_array(uint8_t *array_to_transmit, uint32_t array_size)
{
    const uint32_t CHUNK_SIZE = 4092;
    uint32_t offset = 0;

    while (offset < array_size)
    {
        uint32_t chunk_len = array_size - offset;
        if (chunk_len > CHUNK_SIZE)
        {
            chunk_len = CHUNK_SIZE;
        }

        struct spi_ioc_transfer tr;
        memset(&tr, 0, sizeof(tr));
        tr.tx_buf = reinterpret_cast<unsigned long>(array_to_transmit + offset);
        tr.len = chunk_len;
        tr.speed_hz = _config.spi_speed_hz;
        tr.bits_per_word = 8;

        if (ioctl(_spi_fd, SPI_IOC_MESSAGE(1), &tr) < 0)
        {
            perror("SPI bulk write chunk failed");
            return;
        }

        offset += chunk_len;
    }
}

void SSD1322_HW_DRIVER::SSD1322_HW_msDelay(uint32_t milliseconds)
{
    usleep(milliseconds * 1000);
}
