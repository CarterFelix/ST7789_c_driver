/*****************************************************************************
*  ByteLab Embedded Development Library                                      
*  Copyright (C) 2025 felix
*                                                                            
*  This file is part of ByteLab Framework.                                   
*                                                                            
*  This program is free software; you can redistribute it and/or modify      
*  it under the terms of the GNU General Public License version 3 as         
*  published by the Free Software Foundation.                                
*                                                                            
*  You should have received a copy of the GNU General Public License         
*  along with this program. If not, see <http://www.gnu.org/licenses/>.      
*                                                                            
*  Unless required by applicable law or agreed to in writing, software       
*  distributed under the License is distributed on an "AS IS" BASIS,         
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  
*  See the License for the specific language governing permissions and       
*  limitations under the License.                                            
*                                                                            
*  @file     st7789.h                                                
*  @brief    Driver a st7789 lcd                  
*  @details  Use one SPI and two GPIO           
*                                                                            
*  @author   felix                                                 
*  @email    felixcarter@gmail.com                                            
*  @version  1.0.0.0                                                         
*  @date     2025/11/10                                                     
*  @license  GNU General Public License (GPL) v3                             
*                                                                            
*----------------------------------------------------------------------------
*  Remark         : 示例模板，可根据项目需要调整格式或内容。                 
*----------------------------------------------------------------------------
*  Change History :                                                          
*  <Date>     | <Version> | <Author>       | <Description>                   
*----------------------------------------------------------------------------
*  2025/11/10 | 1.0.0.0   | Felix          | Frist commit                
*----------------------------------------------------------------------------
*                                                                            
*****************************************************************************/

#ifndef ST7789_H_
#define ST7789_H_

#include "spi.h"

#define ST7789_WIDTH 320
#define ST7789_HEIGHT 240

#define ST7789_DC
#define ST7789_SPI_PORT hspi5
#define ST7789_TEST

#define RGB565(r,g,b) (uint16_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|(((b)&0xF8)>>3))

#ifdef ST7789_RST
#define ST7789_RST_PORT  GPIOJ
#define ST7789_RST_PIN   GPIO_PIN_11
#define ST7789_RST_Clr HAL_GPIO_WritePin(ST7789_RST_PORT, ST7789_RST_PIN, GPIO_PIN_RESET)
#define ST7789_RST_Set HAL_GPIO_WritePin(ST7789_RST_PORT, ST7789_RST_PIN, GPIO_PIN_SET)
#else
#define ST7789_RST_Clr() ;
#define ST7789_RST_Set() ;
#endif

#ifdef ST7789_DC
#define ST7789_DC_PORT  GPIOJ
#define ST7789_DC_PIN   GPIO_PIN_11
#define ST7789_DC_Clr() HAL_GPIO_WritePin(ST7789_DC_PORT, ST7789_DC_PIN, GPIO_PIN_RESET)
#define ST7789_DC_Set() HAL_GPIO_WritePin(ST7789_DC_PORT, ST7789_DC_PIN, GPIO_PIN_SET)
#else
#define ST7789_DC_Clr() ;
#define ST7789_DC_Set() ;
#endif


#ifdef ST7789_Select
#define ST7789_Select_PORT  GPIOJ
#define ST7789_Select_PIN   GPIO_PIN_11
#define ST7789_Select() HAL_GPIO_WritePin(ST7789_CS_PORT, ST7789_CS_PIN, GPIO_PIN_RESET)
#define ST7789_UnSelect() HAL_GPIO_WritePin(ST7789_CS_PORT, ST7789_CS_PIN, GPIO_PIN_SET)
#else
#define ST7789_Select() ;
#define ST7789_UnSelect() ;
#endif


#define ST7789_COLOR_MODE_16bit 0x55    //  RGB565 (16bit)
#define ST7789_COLOR_MODE_18bit 0x66    //  RGB666 (18bit)



void ST7789_Init(uint16_t color,uint8_t Rotation);
void ST7789_Clear(uint16_t color);
void ST7789_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data);

#ifdef ST7789_TEST
void ST7789_DisplayTestSequence(void);
#endif


#endif


