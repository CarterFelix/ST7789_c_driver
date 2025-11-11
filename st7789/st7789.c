#include "st7789.h"

#define ABS(x) ((x) > 0 ? (x) : -(x))
#define RGB565(r,g,b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | (((b) & 0xF8) >> 3))

static void ST7789_Write_Cmd(uint8_t cmd)
{
    ST7789_Select();
    ST7789_DC_Clr();
    HAL_SPI_Transmit(&ST7789_SPI_PORT, &cmd, sizeof(cmd), HAL_MAX_DELAY);
}
static void ST7789_Write_Data(uint8_t data)
{
	ST7789_Select();
    ST7789_DC_Set();
    HAL_SPI_Transmit(&ST7789_SPI_PORT, &data, sizeof(data), HAL_MAX_DELAY);
}
static void ST7789_Write_Datas(uint8_t *buff, size_t buff_size)
{
	ST7789_Select();
    ST7789_DC_Set();
    while (buff_size > 0) {
        uint16_t chunk_size = buff_size > 65535 ? 65535 : buff_size;
        HAL_SPI_Transmit(&ST7789_SPI_PORT, buff, chunk_size, HAL_MAX_DELAY);
        buff += chunk_size; 
        buff_size -= chunk_size;
    }
}
void ST7789_Init(uint16_t color,uint8_t Rotation)
{
    uint8_t R;
    HAL_Delay(10);

    ST7789_Write_Cmd(0x36);

    if (Rotation == 0) {R=0x00;}
    else if (Rotation == 1) {R=0x60;}
    else if (Rotation == 2) {R=0xA0;}
    else if (Rotation == 3) {R=0xC0;}
    ST7789_Write_Data(R);

    ST7789_Write_Cmd(0x3A);
    ST7789_Write_Data(0x05);
    ST7789_Write_Cmd(0xB2);		
    ST7789_Write_Data(0x0C);
    ST7789_Write_Data(0x0C);
    ST7789_Write_Data(0x00);
    ST7789_Write_Data(0x33);
    ST7789_Write_Data(0x33);



    ST7789_Write_Cmd(0XB7);		
    ST7789_Write_Data(0x35);	
    ST7789_Write_Cmd(0xBB);		
    ST7789_Write_Data(0x19);	
    ST7789_Write_Cmd(0xC0);		
    ST7789_Write_Data (0x2C);	
    ST7789_Write_Cmd (0xC2);	
    ST7789_Write_Data (0x01);	
    ST7789_Write_Cmd (0xC3);	
    ST7789_Write_Data (0x12);	
    ST7789_Write_Cmd (0xC4);	
    ST7789_Write_Data (0x20);	
    ST7789_Write_Cmd (0xC6);	
    ST7789_Write_Data (0x0F);	
    ST7789_Write_Cmd (0xD0);	
    ST7789_Write_Data (0xA4);	
    ST7789_Write_Data (0xA1);

    ST7789_Write_Cmd(0xE0);
    {
        uint8_t data[] = {0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23};
        ST7789_Write_Datas(data, sizeof(data));
    }

    ST7789_Write_Cmd(0xE1);
    {
        uint8_t data[] = {0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23};
        ST7789_Write_Datas(data, sizeof(data));
    }
    ST7789_Write_Cmd (0x21);
    ST7789_Write_Cmd (0x11);
    ST7789_Write_Cmd (0x29);

    HAL_Delay(50);
    HAL_GPIO_WritePin(GPIOH, GPIO_PIN_6, GPIO_PIN_SET);
    ST7789_Clear(color);
}
void ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t x_start = x0, x_end = x1;
    uint16_t y_start = y0, y_end = y1;
    /* Column Address set */
    ST7789_Write_Cmd(0x2A);
    {
        uint8_t data[] = {x_start >> 8, x_start & 0xFF, x_end >> 8, x_end & 0xFF};
        ST7789_Write_Datas(data, sizeof(data));
    }

    /* Row Address set */
    ST7789_Write_Cmd(0x2B);
    {
        uint8_t data[] = {y_start >> 8, y_start & 0xFF, y_end >> 8, y_end & 0xFF};
        ST7789_Write_Datas(data, sizeof(data));
    }
    /* Write to RAM */
    ST7789_Write_Cmd(0x2C);
}


void ST7789_Clear(uint16_t color)
{
    uint16_t i;
    ST7789_SetAddressWindow(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1);

    uint16_t j;
    for (i = 0; i < ST7789_WIDTH; i++)
        for (j = 0; j < ST7789_HEIGHT; j++) {
            uint8_t data[] = {color >> 8, color & 0xFF};
            ST7789_Write_Datas(data, sizeof(data));
        }
}

void ST7789_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if ((x < 0) || (x >= ST7789_WIDTH) ||(y < 0) || (y >= ST7789_HEIGHT))	return;

    ST7789_SetAddressWindow(x, y, x, y);
    uint8_t data[] = {color >> 8, color & 0xFF};
    ST7789_Write_Datas(data, sizeof(data));
}


void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
	uint16_t i, j;
	ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);
	for (i = y; i <= y + h - 1; i++)
		for (j = x; j <= x + w - 1; j++) {
			uint8_t data[] = {color >> 8, color & 0xFF};
			ST7789_Write_Datas(data, sizeof(data));
		}
    
}

void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data)
{
    if ((x >= ST7789_WIDTH) || (y >= ST7789_HEIGHT))
        return;
    if ((x + w - 1) >= ST7789_WIDTH)
        return;
    if ((y + h - 1) >= ST7789_HEIGHT)
        return;
    ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);
    ST7789_Write_Datas((uint8_t *)data, sizeof(uint16_t) * w * h);
}


#ifdef ST7789_TEST

#include <stdint.h>
/**
 * ============================================================================
 * ST7789 Display Driver - Visual Self-Test Suite
 * ============================================================================
 * 
 * This test section provides a comprehensive suite of visual tests to verify
 * the correct operation of the ST7789 display driver. Tests are compiled only
 * when ST7789_TEST is defined as a preprocessor macro.
 * 
 * Test Components:
 * - ST7789_FillScreenTest()     : Full-screen color cycling (8 colors)
 * - ST7789_ShowDotPattern()     : Sparse dot grid pattern
 * - ST7789_ShowBlockPattern()   : Color block grid pattern
 * - ST7789_DisplayTestSequence(): Complete test sequence
 * 
 * Usage:
 * 1. Define ST7789_TEST in your project's preprocessor definitions
 * 2. After display initialization, call ST7789_DisplayTestSequence()
 * 3. Observe the display and verify:
 *    - All colors display correctly
 *    - Patterns render without corruption or artifacts
 *    - Smooth transitions between test phases
 *    - No flickering or color bleeding
 * 
 * Expected Runtime: Approximately 3 seconds for complete sequence
 * 
 * ============================================================================
 */

/**
 * ST7789_FillScreenTest - Full-screen color fill test.
 * 
 * This function cycles through a predefined set of 8 colors,
 * filling the entire display with each color for 300ms.
 * 
 * Purpose: Verify display response and color accuracy across the full panel.
 * 
 * Expected behavior: Screen should smoothly transition through Red, Green, Blue,
 * White, Black, Yellow, Cyan, and Magenta.
 */
void ST7789_FillScreenTest(void)
{
    /* Define an array of 8 test colors in RGB565 format */
    uint16_t colors[] = {
        RGB565(255,0,0),     /* Red */
        RGB565(0,255,0),     /* Green */
        RGB565(0,0,255),     /* Blue */
        RGB565(255,255,255), /* White */
        RGB565(0,0,0),       /* Black */
        RGB565(255,255,0),   /* Yellow */
        RGB565(0,255,255),   /* Cyan */
        RGB565(255,0,255)    /* Magenta */
    };

    /* Calculate total number of colors in array */
    uint8_t n = sizeof(colors)/sizeof(colors[0]);
    /* Cycle through each color with 300ms delay for visual observation */
    for (uint8_t i=0; i<n; i++) {
        ST7789_Clear(colors[i]);
        HAL_Delay(300);
    }
}

/**
 * ST7789_ShowDotPattern - Dot matrix pattern display test.
 * 
 * Draws a sparse grid of white dots across the entire display,
 * spaced 8 pixels apart horizontally and vertically.
 * 
 * Purpose: Test DrawPoint function and verify pixel precision across the panel.
 * 
 * Expected behavior: Regular grid of white dots on black background.
 */
void ST7789_ShowDotPattern(void)
{
    /* Clear screen to black background */
    ST7789_Clear(RGB565(0,0,0));
    /* Draw white dots in an 8-pixel spaced grid pattern */
    for (uint16_t y=0; y<ST7789_HEIGHT; y+=8) {
        for (uint16_t x=0; x<ST7789_WIDTH; x+=8) {
            /* Draw a single white pixel at (x, y) */
            ST7789_DrawPoint(x, y, RGB565(255,255,255));
        }
    }
}

/**
 * ST7789_ShowBlockPattern - Color block matrix pattern display test.
 * 
 * Fills the display with a grid of colored rectangular blocks (40x40 pixels).
 * Each block color cycles through the predefined palette based on position.
 * 
 * Purpose: Test DrawRectangle function and verify color block rendering quality.
 * 
 * Expected behavior: Grid of colored 40x40 blocks filling the entire display,
 * with colors cycling through the palette in a checkerboard-like pattern.
 */
void ST7789_ShowBlockPattern(void)
{
    /* Define block size (40x40 pixels per block, adjustable if needed) */
    uint16_t block_size = 40;
    /* Define palette of 8 test colors for block rendering */
    uint16_t colors[] = {
        RGB565(255,0,0), RGB565(0,255,0), RGB565(0,0,255),
        RGB565(255,255,0), RGB565(0,255,255), RGB565(255,0,255),
        RGB565(255,255,255), RGB565(0,0,0)
    };
    /* Calculate total colors in palette */
    uint8_t n = sizeof(colors)/sizeof(colors[0]);

    /* Draw blocks row by row, cycling through palette colors */
    for (uint16_t y=0; y<ST7789_HEIGHT; y+=block_size) {
        for (uint16_t x=0; x<ST7789_WIDTH; x+=block_size) {
            /* Select color based on block position using modulo operation */
            uint16_t color = colors[(x/block_size + y/block_size) % n];
            /* Draw a filled rectangular block at (x, y) with specified color */
            ST7789_DrawRectangle(x, y, block_size, block_size, color);
        }
    }
}

/**
 * ST7789_DisplayTestSequence - Complete visual self-test sequence.
 * 
 * Runs a comprehensive series of display tests in sequence:
 * 1. Full-screen color cycling test (8 colors, 300ms each)
 * 2. Dot matrix pattern test
 * 3. Color block grid pattern test
 * 
 * Each test segment includes a 1-second pause before transitioning to the next.
 * 
 * Purpose: Comprehensive visual validation of all major display functions.
 * This sequence is ideal for integration testing during driver initialization.
 * 
 * Expected behavior: Smooth transitions through all three test patterns,
 * with clear visual confirmation of display functionality.
 * 
 * Note: This is a visual self-test. Manual observation is required to verify
 * correct display of colors, patterns, and rendering quality.
 */
void ST7789_DisplayTestSequence(void)
{
    /* Step 1: Full-screen color fill cycle test - verify color accuracy */
    ST7789_FillScreenTest();
    HAL_Delay(1000);
    
    /* Step 2: Dot matrix pattern test - verify DrawPoint precision */
    ST7789_ShowDotPattern();
    HAL_Delay(1000);

    /* Step 3: Color block grid pattern test - verify DrawRectangle rendering */
    ST7789_ShowBlockPattern();
    HAL_Delay(1000);
}


#endif


