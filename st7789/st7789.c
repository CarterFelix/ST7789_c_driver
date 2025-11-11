#include "st7789.h"
#include "main.h"

static uint16_t st7789_width, st7789_height;
volatile uint8_t st7789_dma_busy = 0; // DMA状态标志

#define ABS(x) ((x) > 0 ? (x) : -(x))


// DMA完成回调
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi == &ST7789_SPI_PORT)
        st7789_dma_busy = 0;
}

static inline void ST7789_Wait_DMA(void)
{
    while (st7789_dma_busy);
}

/*------------------------------------
   SPI 写命令（阻塞方式）
------------------------------------*/
static void ST7789_Write_Cmd(uint8_t cmd)
{
    ST7789_Wait_DMA();
    ST7789_Select();
    ST7789_DC_Clr();
    HAL_SPI_Transmit(&ST7789_SPI_PORT, &cmd, 1, HAL_MAX_DELAY);
}

/*------------------------------------
   SPI 写数据（阻塞方式）
------------------------------------*/
static void ST7789_Write_Data(uint8_t data)
{
    ST7789_Wait_DMA();
    ST7789_Select();
    ST7789_DC_Set();
    HAL_SPI_Transmit(&ST7789_SPI_PORT, &data, 1, HAL_MAX_DELAY);
}

/*------------------------------------
   SPI 写多字节数据（阻塞）
------------------------------------*/
static void ST7789_Write_Datas(uint8_t *buff, uint32_t size)
{
    ST7789_Wait_DMA();
    ST7789_Select();
    ST7789_DC_Set();
    HAL_SPI_Transmit(&ST7789_SPI_PORT, buff, size, HAL_MAX_DELAY);
}

/*------------------------------------
   SPI 发送大块数据（DMA方式）
------------------------------------*/
static void ST7789_Write_Datas_DMA(uint16_t *buff, uint32_t size)
{
    ST7789_Wait_DMA();
    ST7789_Select();
    ST7789_DC_Set();
    st7789_dma_busy = 1;
    HAL_SPI_Transmit_DMA(&ST7789_SPI_PORT, (uint8_t *)buff, size * 2);
}

/*------------------------------------
   初始化
------------------------------------*/
inline void ST7789_Init(uint16_t color, uint8_t Rotation)
{
    uint8_t R;
    HAL_Delay(10);

    ST7789_Write_Cmd(0x36);
	
    if (Rotation == 0) {R=0x00;st7789_width=ST7789_HEIGHT;st7789_height=ST7789_WIDTH;}
    else if (Rotation == 1) {R=0x60;st7789_width=ST7789_WIDTH;st7789_height=ST7789_HEIGHT;}
    else if (Rotation == 2) {R=0xA0;st7789_width=ST7789_WIDTH;st7789_height=ST7789_HEIGHT;}
    else if (Rotation == 3) {R=0xC0;st7789_width=ST7789_HEIGHT;st7789_height=ST7789_WIDTH;}
	R |= 0x08;  // 设置为BGR
    ST7789_Write_Data(R);

    ST7789_Write_Cmd(0x3A);
    ST7789_Write_Data(0x05);

    ST7789_Write_Cmd(0xB2);
    uint8_t seq1[] = {0x0C,0x0C,0x00,0x33,0x33};
    ST7789_Write_Datas(seq1, sizeof(seq1));

    ST7789_Write_Cmd(0xB7); ST7789_Write_Data(0x35);
    ST7789_Write_Cmd(0xBB); ST7789_Write_Data(0x19);
    ST7789_Write_Cmd(0xC0); ST7789_Write_Data(0x2C);
    ST7789_Write_Cmd(0xC2); ST7789_Write_Data(0x01);
    ST7789_Write_Cmd(0xC3); ST7789_Write_Data(0x12);
    ST7789_Write_Cmd(0xC4); ST7789_Write_Data(0x20);
    ST7789_Write_Cmd(0xC6); ST7789_Write_Data(0x0F);
    ST7789_Write_Cmd(0xD0); ST7789_Write_Data(0xA4); ST7789_Write_Data(0xA1);

    ST7789_Write_Cmd(0xE0);
    uint8_t data1[] = {0xD0,0x04,0x0D,0x11,0x13,0x2B,0x3F,0x54,0x4C,0x18,0x0D,0x0B,0x1F,0x23};
    ST7789_Write_Datas(data1, sizeof(data1));

    ST7789_Write_Cmd(0xE1);
    uint8_t data2[] = {0xD0,0x04,0x0C,0x11,0x13,0x2C,0x3F,0x44,0x51,0x2F,0x1F,0x1F,0x20,0x23};
    ST7789_Write_Datas(data2, sizeof(data2));

    ST7789_Write_Cmd(0x21);
    ST7789_Write_Cmd(0x11);
    HAL_Delay(120);
    ST7789_Write_Cmd(0x29);

    ST7789_Clear(color);
}

/*------------------------------------
   设置显示区域
------------------------------------*/
void ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    ST7789_Write_Cmd(0x2A);
    uint8_t data1[] = {x0>>8, x0&0xFF, x1>>8, x1&0xFF};
    ST7789_Write_Datas(data1, sizeof(data1));

    ST7789_Write_Cmd(0x2B);
    uint8_t data2[] = {y0>>8, y0&0xFF, y1>>8, y1&0xFF};
    ST7789_Write_Datas(data2, sizeof(data2));

    ST7789_Write_Cmd(0x2C);
}

/*------------------------------------
   清屏（DMA）
------------------------------------*/
void ST7789_Clear(uint16_t color)
{
    ST7789_SetAddressWindow(0, 0, st7789_width - 1, st7789_height - 1);
    static uint16_t line_buf[240];
    for (uint16_t i = 0; i < st7789_width; i++)
        line_buf[i] = color;

    for (uint16_t j = 0; j < st7789_height; j++) {
        ST7789_Write_Datas_DMA(line_buf, st7789_width);
        ST7789_Wait_DMA();
    }
}

/*------------------------------------
   画点
------------------------------------*/
void ST7789_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= st7789_width || y >= st7789_height) return;

    ST7789_SetAddressWindow(x, y, x, y);
    uint16_t data = color;
    ST7789_Write_Datas((uint8_t *)&data, 2);
}

/*------------------------------------
   绘制矩形
------------------------------------*/
void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);
    static uint16_t buf[240];
    if (w > 240) w = 240;

    for (uint16_t i = 0; i < w; i++)
        buf[i] = color;

    for (uint16_t j = 0; j < h; j++) {
        ST7789_Write_Datas_DMA(buf, w);
        ST7789_Wait_DMA();
    }
}

/*------------------------------------
   绘制图像
------------------------------------*/
void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data)
{
    if ((x >= st7789_width) || (y >= st7789_height)) return;
    if ((x + w - 1) >= st7789_width) return;
    if ((y + h - 1) >= st7789_height) return;

    ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    uint32_t total = w * h;
    const uint16_t *ptr = data;

    while (total > 0) {
        uint32_t chunk = (total > 240) ? 240 : total;
        ST7789_Write_Datas_DMA((uint16_t *)ptr, chunk);
        ST7789_Wait_DMA();
        ptr += chunk;
        total -= chunk;
    }
}


















#ifdef ST7789_TEST

#include <stdint.h>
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
    }
}

void ST7789_ShowDotPattern(void)
{
    /* Clear screen to black background */
    ST7789_Clear(RGB565(0,0,0));
    /* Draw white dots in an 8-pixel spaced grid pattern */
    for (uint16_t y=0; y<st7789_height; y+=8) {
        for (uint16_t x=0; x<st7789_width; x+=8) {
            /* Draw a single white pixel at (x, y) */
            ST7789_DrawPoint(x, y, RGB565(255,255,255));
        }
    }
}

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
    for (uint16_t y=0; y<st7789_height; y+=block_size) {
        for (uint16_t x=0; x<st7789_width; x+=block_size) {
            /* Select color based on block position using modulo operation */
            uint16_t color = colors[(x/block_size + y/block_size) % n];
            /* Draw a filled rectangular block at (x, y) with specified color */
            ST7789_DrawRectangle(x, y, block_size, block_size, color);
        }
    }
}


#include "image.h"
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
	ST7789_DrawImage(10,10,100,100,gImage_logo);
	HAL_Delay(1000);
}



#endif


