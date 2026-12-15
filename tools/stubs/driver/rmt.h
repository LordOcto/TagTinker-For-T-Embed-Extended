#pragma once
#include <stdint.h>
typedef int esp_err_t; typedef int gpio_num_t;
#define ESP_OK 0
#define RMT_CHANNEL_1 1
typedef int rmt_channel_t;
enum { RMT_MODE_TX, RMT_CARRIER_LEVEL_HIGH, RMT_IDLE_LEVEL_LOW };
typedef struct { uint32_t duration0 : 15; uint32_t level0 : 1; uint32_t duration1 : 15; uint32_t level1 : 1; } rmt_item32_t;
typedef struct {
    int rmt_mode; rmt_channel_t channel; gpio_num_t gpio_num; int clk_div; int mem_block_num;
    struct { bool carrier_en; int carrier_freq_hz; int carrier_duty_percent; int carrier_level;
             bool idle_output_en; int idle_level; bool loop_en; } tx_config;
} rmt_config_t;
esp_err_t rmt_config(const rmt_config_t*); esp_err_t rmt_driver_install(rmt_channel_t, int, int);
esp_err_t rmt_driver_uninstall(rmt_channel_t);
esp_err_t rmt_write_items(rmt_channel_t, const rmt_item32_t*, int, bool);
void gpio_reset_pin(gpio_num_t);
