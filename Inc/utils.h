/*
 * utils.h
 *
 *  Created on: Jun 16, 2018
 *      Author: g8ecj
 */

#ifndef UTILS_H_
#define UTILS_H_


#include "stdbool.h"
#include "assert.h"


typedef struct {
  uint8_t sec;
  uint8_t min;
  uint8_t hour;
  uint8_t dow;
  uint8_t day;
  uint8_t month;
  uint8_t year;
  uint16_t doy;    // not BCD!
}RT_t;

#define SECS_YR_2000  ((time_t)(946684800UL)) // the time at the start of y2k based from 12:00:00 1-1-1970


// various utility functions that live in NGPMain
uint32_t DWT_Delay_Init (void);
void DWT_Trace_Setting (int8_t param, int8_t count);
void itm_printf (const char* fmt, ...);
void itm_putdata (uint8_t data);

__STATIC_INLINE uint32_t
ITM_SendData (uint8_t Channel, uint32_t Data, uint8_t DataSizeInBytes)
{

#if 0
  assert(Channel < 32);
  assert(DataSizeInBytes <= 4);                       /* 1, 2, 4 are valid */
  assert((ITM->TCR & ITM_TCR_ITMENA_Msk) != 0UL);  /* ITM enabled */
  assert((ITM->TER & (1UL << Channel)  ) != 0UL);  /* ITM Port enabled? */
#else
   if ((Channel < 32) && (DataSizeInBytes <= 4) && /* 1, 2, 4 are valid */
       ((ITM->TCR & ITM_TCR_ITMENA_Msk) != 0UL) && /* ITM enabled */
       ((ITM->TER & (1UL << Channel)) != 0UL))     /* ITM Port enabled? */
#endif
   {

      /* Wait for the buffer to clear */
      while (ITM->PORT[Channel].u32 == 0UL)
      {
         __NOP ();
      }

      if (DataSizeInBytes == 1)
      {
         ITM->PORT[Channel].u8 = (uint8_t) Data;
      }
      else if (DataSizeInBytes == 2)
      {
         ITM->PORT[Channel].u16 = (uint16_t) Data;
      }
      else
      {
         ITM->PORT[Channel].u32 = (uint32_t) Data;
      }
   }

   return (Data);
}

void hardware_reset (void);

uint32_t DWT_micros(void);
int16_t RandRange (uint16_t n);
bool match (const char *pattern, const char *candidate, int16_t p, int16_t c);
bool String2Hex (char * hexbuffer, char * string, uint16_t length);
bool Hex2String (char * string, char * hexbuffer, uint16_t length);
uint32_t bit_reverse (uint32_t n);
void ADC_init (void);
int16_t readVcc (uint8_t channel);

HAL_StatusTypeDef ReadDateTime (RT_t* calendartime);
HAL_StatusTypeDef WriteDateTime (RT_t* calendartime);
void save_to_rtc (uint8_t reg, uint32_t value);
uint32_t get_from_rtc(uint8_t reg);
uint32_t calendar_to_epoch (RT_t * rtc);
void epoch_to_calendar (uint32_t t, RT_t* rtc);



#endif /* UTILS_H_ */
