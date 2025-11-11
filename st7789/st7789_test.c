/*
 * st7789_test.c
 * Comprehensive self-test implementation for ST7789 driver
 *
 * 说明（中文）：
 * - 该自检函数为“视觉”自检，用于在开发板上运行以验证驱动各接口行为。
 * - 因为驱动没有读回寄存器或帧缓存的接口，测试主要通过绘制不同图形/颜色并人工观察。
 * - 函数会返回 0 表示完成所有步骤（表示测试流程执行成功），非 0 表示在运行中遇到明显异常（例如传入参数导致早期返回）。
 */

#include "st7789_test.h"
#include "st7789.h"
#include "spi.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

/* RGB565 helper */
#define RGB565(r,g,b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | (((b) & 0xF8) >> 3))

/* Some handy colors */
#define COLOR_BLACK 0x0000
#define COLOR_WHITE 0xFFFF
#define COLOR_RED   RGB565(255,0,0)
#define COLOR_GREEN RGB565(0,255,0)
#define COLOR_BLUE  RGB565(0,0,255)
#define COLOR_YELLOW RGB565(255,255,0)
#define COLOR_CYAN RGB565(0,255,255)
#define COLOR_MAGENTA RGB565(255,0,255)

/* Small delay wrapper */
static inline void _delay_ms(uint32_t ms) { HAL_Delay(ms); }

/* Draw a filled rectangle by reusing DrawRectangle (which currently writes every pixel)
   The driver already provides DrawRectangle; keep simple wrapper for clarity. */
static void _fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    ST7789_DrawRectangle(x, y, w, h, color);
}

void ST7789_DrawColorBar(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t band = w / 8;
    uint16_t colors[8] = {COLOR_BLACK, COLOR_WHITE, COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW, COLOR_CYAN, COLOR_MAGENTA};
    for (int i = 0; i < 8; ++i) {
        uint16_t bx = x + i * band;
        uint16_t bw = (i == 7) ? (w - (band * 7)) : band;
        _fill_rect(bx, y, bw, h, colors[i]);
    }
}

/* Draw a diagonal line by plotting points */
static void _draw_diagonal(uint16_t x, uint16_t y, uint16_t len, uint16_t color)
{
    for (uint16_t i = 0; i < len; ++i) {
        ST7789_DrawPoint(x + i, y + i, color);
    }
}

/* Create a tiny 16x16 test image in memory (RGB565 array) */
static void _create_test_image(uint8_t *buf, uint16_t w, uint16_t h)
{
    uint16_t *p = (uint16_t *)buf;
    for (uint16_t j = 0; j < h; ++j) {
        for (uint16_t i = 0; i < w; ++i) {
            /* simple gradient */
            uint8_t r = (i * 255) / (w - 1);
            uint8_t g = (j * 255) / (h - 1);
            uint8_t b = ((i + j) * 255) / (w + h - 2);
            *p++ = RGB565(r, g, b);
        }
    }
}

/* Main comprehensive self-test routine.
   Note: This function performs visual tests; it cannot auto-verify pixel contents because
   the driver lacks readback APIs. The return value only indicates that the test sequence
   ran to completion (0) or aborted early (>0).
*/
int ST7789_SelfTest(void)
{
    printf("ST7789 self-test start\r\n");

    const uint16_t sw = ST7789_WIDTH;
    const uint16_t sh = ST7789_HEIGHT;

    /* Rotation sweep: init and draw basic patterns for each rotation */
    for (uint8_t rot = 0; rot < 4; ++rot) {
        printf("Init rotation %u\r\n", rot);
        /* initialize with white background */
        ST7789_Init(COLOR_WHITE, rot);
        _delay_ms(200);

        /* clear to black, then show a color bar at top */
        ST7789_Clear(COLOR_BLACK);
        _delay_ms(50);

        /* color bar */
        ST7789_DrawColorBar(0, 0, sw, sh / 8);
        _delay_ms(200);

        /* Draw center rectangle frame */
        uint16_t rw = sw / 2, rh = sh / 2;
        uint16_t rx = (sw - rw) / 2, ry = (sh - rh) / 2;
        ST7789_DrawRectangle(rx, ry, rw, rh, COLOR_WHITE);
        _delay_ms(150);

        /* diagonal lines inside frame */
        _draw_diagonal(rx, ry, (rw < rh ? rw : rh), COLOR_RED);
        _delay_ms(150);

        /* draw center pixel */
        ST7789_DrawPoint(sw / 2, sh / 2, COLOR_GREEN);
        _delay_ms(150);

        /* draw small test image at bottom-right */
        const uint16_t iw = 32, ih = 32;
        uint16_t imgbuf[iw * ih];
        _create_test_image((uint8_t *)imgbuf, iw, ih);
        ST7789_DrawImage(sw - iw - 4, sh - ih - 4, iw, ih, (const uint8_t *)imgbuf);
        _delay_ms(300);

        /* quick out-of-bounds sanity calls (should be no-op and not crash) */
        printf("Calling DrawPoint out-of-bounds checks\r\n");
        ST7789_DrawPoint(0xFFFF, 0xFFFF, COLOR_RED);
        ST7789_DrawPoint(sw + 10, sh + 10, COLOR_RED);
        ST7789_DrawImage(sw - 10, sh - 10, 20, 20, (const uint8_t *)imgbuf); /* partially out-of-bounds - driver will return */
        _delay_ms(200);
    }

    /* Final: flash a few full-screen colors */
    const uint16_t flash_colors[] = {COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_WHITE, COLOR_BLACK};
    for (size_t i = 0; i < sizeof(flash_colors) / sizeof(flash_colors[0]); ++i) {
        ST7789_Clear(flash_colors[i]);
        _delay_ms(300);
    }

    /* Restore to black at end */
    ST7789_Clear(COLOR_BLACK);
    _delay_ms(100);

    printf("ST7789 self-test finished (visual check).\r\n");
    return 0;
}
