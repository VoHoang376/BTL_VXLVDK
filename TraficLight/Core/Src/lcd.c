#include "lcd.h"
#include <stdio.h>
#include <string.h>
#include "global.h"
#include "dht20.h"

static I2C_HandleTypeDef *lcd_i2c = NULL;

#define LCD_RS          0x01
#define LCD_EN          0x04
#define LCD_BACKLIGHT   0x08

static void lcd_send_internal(uint8_t data, uint8_t flags) {
    if (lcd_i2c == NULL) return;

    uint8_t up = data & 0xF0;
    uint8_t lo = (data << 4) & 0xF0;

    uint8_t data_arr[4];
    data_arr[0] = up | flags | LCD_BACKLIGHT | LCD_EN;
    data_arr[1] = up | flags | LCD_BACKLIGHT;
    data_arr[2] = lo | flags | LCD_BACKLIGHT | LCD_EN;
    data_arr[3] = lo | flags | LCD_BACKLIGHT;

    HAL_I2C_Master_Transmit(lcd_i2c, LCD_I2C_ADDR, data_arr, 4, 20);
}

static void lcd_send_cmd(uint8_t cmd) {
    lcd_send_internal(cmd, 0);
}

static void lcd_send_data(uint8_t data) {
    lcd_send_internal(data, LCD_RS);
}

void lcd_init(I2C_HandleTypeDef *hi2c) {
    lcd_i2c = hi2c;

    HAL_Delay(50);
    lcd_send_cmd(0x30);
    HAL_Delay(5);
    lcd_send_cmd(0x30);
    HAL_Delay(1);
    lcd_send_cmd(0x30);
    HAL_Delay(10);
    lcd_send_cmd(0x20);
    HAL_Delay(10);

    lcd_send_cmd(0x28);
    HAL_Delay(1);
    lcd_send_cmd(0x08);
    HAL_Delay(1);
    lcd_send_cmd(0x01);
    HAL_Delay(2);
    lcd_send_cmd(0x06);
    HAL_Delay(1);
    lcd_send_cmd(0x0C);
}

void lcd_clear(void) {
    lcd_send_cmd(0x01);
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t row_offsets[] = {0x80, 0xC0};
    if (row > 1) row = 1;
    if (col > 15) col = 15;
    lcd_send_cmd(row_offsets[row] + col);
}

void lcd_print_str(const char *str) {
    while (*str) {
        lcd_send_data((uint8_t)(*str));
        str++;
    }
}

void lcd_print_int(int32_t num) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%ld", (long)num);
    lcd_print_str(buf);
}

void lcd_print_float(float num, uint8_t decimals) {
    char buf[16];
    if (num < 0) {
        lcd_print_str("-");
        num = -num;
    }
    int32_t int_part = (int32_t)num;
    if (decimals == 0) {
        snprintf(buf, sizeof(buf), "%ld", (long)int_part);
    } else {
        int32_t mult = 1;
        for (uint8_t i = 0; i < decimals; i++) mult *= 10;
        int32_t frac_part = (int32_t)((num - (float)int_part) * mult + 0.5f);
        if (frac_part >= mult) {
            int_part++;
            frac_part = 0;
        }
        if (decimals == 1) {
            snprintf(buf, sizeof(buf), "%ld.%01ld", (long)int_part, (long)frac_part);
        } else {
            snprintf(buf, sizeof(buf), "%ld.%02ld", (long)int_part, (long)frac_part);
        }
    }
    lcd_print_str(buf);
}

static char prev_line0[17] = "";
static char prev_line1[17] = "";

void lcd_display_update_task(void) {
    char line0[17];
    char line1[17];

    switch (mode) {
        case MODE_NORMAL:
            switch (status_auto) {
                case AUTO_RED1_GREEN2:
                    snprintf(line0, sizeof(line0), "AUTO R1-G2  %02ds ", auto_counter);
                    break;
                case AUTO_RED1_YELLOW2:
                    snprintf(line0, sizeof(line0), "AUTO R1-Y2  %02ds ", auto_counter);
                    break;
                case AUTO_GREEN1_RED2:
                    snprintf(line0, sizeof(line0), "AUTO G1-R2  %02ds ", auto_counter);
                    break;
                case AUTO_YELLOW1_RED2:
                    snprintf(line0, sizeof(line0), "AUTO Y1-R2  %02ds ", auto_counter);
                    break;
                default:
                    snprintf(line0, sizeof(line0), "AUTO STARTING...");
                    break;
            }
            break;

        case MODE_MANUAL:
            switch (status_manual) {
                case MAN_RED_GREEN:
                    snprintf(line0, sizeof(line0), "MAN  R1-G2  HOLD");
                    break;
                case MAN_RED_YELLOW:
                    snprintf(line0, sizeof(line0), "MAN  R1-Y2  HOLD");
                    break;
                case MAN_GREEN_RED:
                    snprintf(line0, sizeof(line0), "MAN  G1-R2  HOLD");
                    break;
                case MAN_YELLOW_RED:
                    snprintf(line0, sizeof(line0), "MAN  Y1-R2  HOLD");
                    break;
                default:
                    snprintf(line0, sizeof(line0), "MAN  HOLD...    ");
                    break;
            }
            break;

        case MODE_TUNE_GREEN:
            snprintf(line0, sizeof(line0), "TUN GRN %02d->%02ds ", temp_green, time_green);
            break;

        case MODE_TUNE_YELLOW:
            snprintf(line0, sizeof(line0), "TUN YEL %02d->%02ds ", temp_yellow, time_yellow);
            break;

        default:
            snprintf(line0, sizeof(line0), "SYSTEM INIT...  ");
            break;
    }

    DHT20_Data_t env = dht20_get_data();
    if (env.is_valid) {
        int t_int = (int)env.temperature;
        int t_dec = (int)((env.temperature - t_int) * 10.0f + 0.5f);
        int h_int = (int)env.humidity;
        int h_dec = (int)((env.humidity - h_int) * 10.0f + 0.5f);
        snprintf(line1, sizeof(line1), "T:%02d.%01dC  H:%02d.%01d%%", t_int, t_dec, h_int, h_dec);
    } else {
        snprintf(line1, sizeof(line1), "DHT20 Reading...");
    }

    if (strcmp(line0, prev_line0) != 0) {
        lcd_set_cursor(0, 0);
        lcd_print_str(line0);
        strcpy(prev_line0, line0);
    }

    if (strcmp(line1, prev_line1) != 0) {
        lcd_set_cursor(1, 0);
        lcd_print_str(line1);
        strcpy(prev_line1, line1);
    }
}
