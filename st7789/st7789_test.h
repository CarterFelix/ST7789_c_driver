/*
 * st7789_test.h
 * Comprehensive self-test API for ST7789 driver
 */
#ifndef ST7789_TEST_H_
#define ST7789_TEST_H_

#include <stdint.h>

/* Run a comprehensive self test. Returns 0 on success (visual verification), non-zero on early error. */
int ST7789_SelfTest(void);

/* Helper to draw a color bar strip */
void ST7789_DrawColorBar(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

#endif /* ST7789_TEST_H_ */
