/*
 * utils.c
 *
 *  Created on: Sep 10, 2019
 *      Author: robin
 */

#include "main.h"

#include <ctype.h>
#include <stdarg.h> 
#include "utils.h"

#include "usbd_cdc_if.h"

// seconds between 1970 and 2000
#define UNIX_EPOCH        946684800


extern RTC_HandleTypeDef hrtc;

uint32_t HAL_ReadRTCSeconds(RTC_HandleTypeDef *hrtc);
HAL_StatusTypeDef HAL_WriteRTCSeconds(RTC_HandleTypeDef *hrtc, uint32_t TimeCounter);

uint32_t
DWT_micros(void)
{
   return DWT->CYCCNT / (HAL_RCC_GetHCLKFreq () / 1000000);
}


/**
 * @brief  Initializes DWT_Clock_Cycle_Count for DWT_Delay_us function
 * @return Error DWT counter
 *         1: clock cycle counter not started
 *         0: clock cycle counter works
 */
uint32_t
DWT_Delay_Init (void)
{
   /* Disable TRC */
   CoreDebug->DEMCR &= ~CoreDebug_DEMCR_TRCENA_Msk;   // ~0x01000000;
   /* Enable TRC */
   CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   // 0x01000000;

#if NGP_F7
   DWT->LAR = 0xC5ACCE55;           // unlock
#endif

   /* Disable clock cycle counter */
   DWT->CTRL &= ~DWT_CTRL_CYCCNTENA_Msk;   //~0x00000001;
   /* Enable  clock cycle counter */
   DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;   //0x00000001;

   /* Reset the clock cycle counter value */
   DWT->CYCCNT = 0;
   // wait a short while
   volatile uint32_t i;
   for (i = 0; i < 100000; i++);

   /* Check if clock cycle counter has started */
   if (DWT->CYCCNT)
      return 0; /*clock cycle counter started*/
   else
      return 1; /*clock cycle counter not started*/
}


// enable float implementation of printf
asm (".global _printf_float");

#include  <errno.h>
#include  <sys/unistd.h> // STDOUT_FILENO, STDERR_FILENO



// rand returns a 31 bit value which isn't very helpful when we want mostly 8 or 16 bit values.
// get a range centred on the parameter i.e. n = 10 returns rand +/- 5

int16_t
RandRange (uint16_t n)
{
   uint32_t r;

   if (n == 0)
      return 0;

   // Chop off all of the values that would cause skew...
   uint32_t end = RAND_MAX / n;   // truncate skew
   if (end == 0L)
      Error_Handler ();
   end *= n;

   // ... and ignore results from rand() that fall above that limit.
   // (Worst case the loop condition should succeed 50% of the time,
   // so we can expect to bail out of this loop pretty quickly.)
   while ((r = rand ()) >= end)
      ;

   return (uint16_t) (r % n) - (n / 2);
}

bool
match (const char *pattern, const char *candidate, int16_t p, int16_t c)
{
   if (pattern[p] == '\0')
   {
      return candidate[c] == '\0';
   }
   else if (pattern[p] == '*')
   {
      for (; candidate[c] != '\0'; c++)
      {
         if (match (pattern, candidate, p + 1, c))
            return true;
      }
      return match (pattern, candidate, p + 1, c);
   }
   else if (pattern[p] != '?' && toupper(pattern[p]) != toupper(candidate[c]))
   {
      return false;
   }
   else
   {
      return match (pattern, candidate, p + 1, c + 1);
   }
}

bool
String2Hex (char * hexbuffer, char * string, uint16_t length)
{
   uint16_t i, p;
   const char hex[] = {"0123456789ABCDEF"};

   // check that the string will fit in the output buffer
   if ((strlen(string) * 2) + 1 > length)
      return false;

   for (i = 0, p = 0; i < strlen(string); i++)
   {
      hexbuffer[p++] = hex[(string[i] >> 4) & 0xf];
      hexbuffer[p++] = hex[string[i] & 0xf];
   }
   hexbuffer[p] = 0;

   return true;

}
bool
Hex2String (char * string, char * hexbuffer, uint16_t length)
{
   uint16_t i;
   uint8_t hex, c = 0;

   // check for odd number of hex characters
   if (length & 1)
      return false;

   for (i = 0; i < length; i++)
   {
      hex = hexbuffer[i];
      if ((hex >= '0') && (hex <= '9'))
         c |= hex - '0';
      else if ((hex >= 'A') && (hex <= 'F'))
         c |= hex - 'A' + 10;
      else if ((hex >= 'a') && (hex <= 'f'))
         c |= hex - 'a' + 10;
      else
         return false;
      // every other hex char we have a byte so store it
      if (i & 1)
      {
         string[i / 2] = c;
         c = 0;
      }
      else
         c <<= 4;
   }
   return true;
}





// Lookup table holding the length of each month for a non-leap year
const uint8_t dm[12] = 
{
   31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};


// calculate time in seconds since midnight, 1st Jan 2000 from date & time
uint32_t
calendar_to_epoch (RT_t * rtc)
{
   uint8_t i;
   uint32_t t;

   t = (rtc->year * 365);           // days in year
   for (i = 0; i < rtc->year; i += 4)
      t += 1;                   // leap years (includes 2000, excludes current year)

   if ((rtc->month > 2) && ((rtc->year & 3) == 0))
      t += 1;                   // add leap day for this leap year

   for (i = 0; i < (rtc->month - 1); i++)
      t += dm[i];             // days in month (not including this month!!) - non leap-year set

   t += rtc->day - 1;            // don't include today!!
   t *= 24;                      // days -> hours
   t += rtc->hour;
   t *= 60;
   t += rtc->min;
   t *= 60;
   t += rtc->sec;
   t += SECS_YR_2000;              // correction to base to 1970 (Unix time)
   return t;
}


// Convert seconds to calendar year, day of year, day of week, hours, minutes, seconds
void
epoch_to_calendar (uint32_t t, RT_t* rtc)
{
   t -= SECS_YR_2000;
   rtc->sec = t % 60;
   t /= 60;
   rtc->min = t % 60;
   t /= 60;
   rtc->hour = t % 24;
   uint16_t days = t / 24;
   rtc->dow = ((days + 4) % 7) + 1; // Day of week
   uint8_t leap;
   for (rtc->year = 0;; ++rtc->year)
   {
      leap = rtc->year % 4 == 0;
      if (days < 365U + leap)
         break;
      days -= 365 + leap;
   }
   for (rtc->month = 1; rtc->month < 12; ++rtc->month)
   {
      uint8_t daysPerMonth = dm[rtc->month - 1];
      if (leap && rtc->month == 2)
         ++daysPerMonth;
      if (days < daysPerMonth)
         break;
      days -= daysPerMonth;
   }
   rtc->day = days + 1;
}



HAL_StatusTypeDef
ReadDateTime (RT_t* calendartime)
{
   HAL_StatusTypeDef ret = HAL_OK;

#ifdef STM32F103xB
   uint32_t epoch;
   epoch = HAL_ReadRTCSeconds(&hrtc);
   epoch_to_calendar (epoch, calendartime);
#else
   RTC_DateTypeDef sdate;
   RTC_TimeTypeDef stime;
   /* Get the RTC current Time */
   ret = HAL_RTC_GetTime (&hrtc, &stime, RTC_FORMAT_BIN);
   /* Get the RTC current Date */
   ret |= HAL_RTC_GetDate (&hrtc, &sdate, RTC_FORMAT_BIN);

   calendartime->sec = stime.Seconds;
   calendartime->min = stime.Minutes;
   calendartime->hour = stime.Hours;
   calendartime->day = sdate.Date;
   calendartime->month = sdate.Month;
   calendartime->year = sdate.Year;
#endif
   return ret;
}

HAL_StatusTypeDef
WriteDateTime (RT_t* calendartime)
{
   HAL_StatusTypeDef ret;

#ifdef STM32F103xB
   uint32_t epoch;
   epoch = calendar_to_epoch (calendartime);
   ret = HAL_WriteRTCSeconds(&hrtc, epoch);
#else
   RTC_DateTypeDef sdate;
   RTC_TimeTypeDef stime;

   sdate.Date = calendartime->day;
   sdate.Month = calendartime->month;
   sdate.Year = calendartime->year;
   stime.Seconds = calendartime->sec;
   stime.Minutes = calendartime->min;
   stime.Hours = calendartime->hour;
   stime.TimeFormat = RTC_HOURFORMAT12_AM;
   stime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
   stime.StoreOperation = RTC_STOREOPERATION_RESET;
   ret = HAL_RTC_SetDate (&hrtc, &sdate, RTC_FORMAT_BIN);
   ret |=HAL_RTC_SetTime (&hrtc, &stime, RTC_FORMAT_BIN);
#endif

   return ret;
}



// register goes frortc->month0 to 9
void
save_to_rtc (uint8_t reg, uint32_t value)
{
   HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1 + reg, value);
}

uint32_t
get_from_rtc(uint8_t reg)
{
   return HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1 + reg);
}



uint32_t
bit_reverse (uint32_t n)
{
   n = ((n & 0xAAAAAAAA) >> 1) | ((n & 0x55555555) << 1);
   n = ((n & 0xCCCCCCCC) >> 2) | ((n & 0x33333333) << 2);
   n = ((n & 0xF0F0F0F0) >> 4) | ((n & 0x0F0F0F0F) << 4);
   n = ((n & 0xFF00FF00) >> 8) | ((n & 0x00FF00FF) << 8);
   return (n >> 16) | (n << 16);
}


extern ADC_HandleTypeDef hadc1;

// calibrate the A/D converters
void
ADC_init (void)
{

#ifdef STM32F103xB
   if (HAL_ADCEx_Calibration_Start (&hadc1) != HAL_OK)
   {
      /* calibration error */
      Error_Handler ();
   }
#endif
}



int16_t
readVcc (uint8_t channel)
{
   int16_t value = 0;
   ADC_ChannelConfTypeDef sConfig;

   // Configure Regular Channel
   sConfig.Channel = channel;
   sConfig.Rank = 1;
//    sConfig.SingleDiff = ADC_SINGLE_ENDED;
//    sConfig.SamplingTime = ADC_SAMPLETIME_181CYCLES_5;
//   sConfig.OffsetNumber = ADC_OFFSET_NONE;
//   sConfig.Offset = 0;
   if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
      return -1;

   // get the vrefint value specific to our vdd voltage
   HAL_ADC_Start (&hadc1);
   if (HAL_ADC_PollForConversion (&hadc1, 100) == HAL_OK)
      value = (uint16_t) HAL_ADC_GetValue (&hadc1);
   HAL_ADC_Stop (&hadc1);
   value = value * 3300 / 4095;        // convert to mV

   return value * 2;
}

/*
 * Fire up OpenOCD with something like 
 *    "opt/xPacks/openocd/0.10.0-13/bin/openocd -f board/st_nucleo_f3.cfg"
 * Fire up GDB with something like 
 *    "opt/xPacks/arm-none-eabi-gcc/xpack-arm-none-eabi-gcc-9.2.1-1.1/bin/arm-none-eabi-gdb ~/work/src/stm32_combined/Target/smartRevD/build/smartRevD.elf"
 * Use the following commands to gdb
 *    "target remote :3333"
 *    "load"
 *    "monitor tpiu config internal itm.fifo uart off 64000000"
 *    "monitor itrtc->monthport 0 on"
 *    "continue"
 * Use RST=An where n is the number of PostPreset counts to use. 7 seems to work well
 * Truncate fifo file between sessions to get fresh capture data with
 *    ":>itm.fifo"
*/

// only botton 4 bits valid, extra bits toggle prescaler
// assumes counter has already been started (above)
void
DWT_Trace_Setting (int8_t param, int8_t count)
{
   uint8_t prescale = 0;
   uint8_t pcsample = 0;
   uint8_t ints = 0;
   static uint32_t TPI_CLOCK_RATE = 2000000;          // default 2MHz
   
//   extern  uint8_t DataPacket[];

   CoreDebug->DEMCR &= ~CoreDebug_DEMCR_TRCENA_Msk; // ~0x01000000;

// F1 processor does not support alternate functions in the same way as other lines
#ifndef STM32F103xB
   GPIO_InitTypeDef GPIO_InitStruct;

   // always stop the GPIO & set up the SWO alternate function
   HAL_GPIO_DeInit (JTDO_TRACESWO_GPIO_Port, JTDO_TRACESWO_Pin);
   GPIO_InitStruct.Pin = JTDO_TRACESWO_Pin;
   GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
   GPIO_InitStruct.Pull = GPIO_NOPULL;
   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
   GPIO_InitStruct.Alternate = GPIO_AF0_TRACE;
   HAL_GPIO_Init (JTDO_TRACESWO_GPIO_Port, &GPIO_InitStruct);
#endif
   switch (param)
   {
      case 0:              // turn off trace
         DWT->CTRL = 0;
         ITM->LAR = 0xC5ACCE55;
         ITM->TCR = 0;
         if (count)
            TPI_CLOCK_RATE = count * 1000000;      // convert parameter to MHz
         else
            TPI_CLOCK_RATE = 2000000;
         return;
      case 1:
         pcsample = 1;     // enable PC samples
         ints = 0;
         break;
      case 2:              // enable exception trace
         pcsample = 0;
         ints = 1;
         break;
      default:              // enable watchpoint or print
         pcsample = 0;
         ints = 0;
         break;
   }

   // higher postscale value used to increase prescale
   if (count > 15)
      prescale = 1;
   count &= 15;

   /* Configure Trace Port Interface Unit */
   CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; // Enable access to registers

   DBGMCU->CR |= DBGMCU_CR_TRACE_IOEN; // Enable IO trace pins

   if (!(DBGMCU->CR & DBGMCU_CR_TRACE_IOEN))
   {
      // Some (all?) STM32s don't allow writes to DBGMCU register until
      // C_DEBUGEN in CoreDebug->DHCSR is set. This cannot be set by the
      // CPU itself, so in practice you need to connect to the CPU with
      // a debugger once before resetting it.
      return;
   }
   
   TPI->ACPR = (HAL_RCC_GetHCLKFreq () / TPI_CLOCK_RATE) - 1;       // Trace clock = HCLK/(x+1) = 2MHz = UART 's baudrate
                                                 // The HCLK of F105 is 8MHz so x is 0, and the F103 is 72MHz so x is 8
   TPI->SPPR = 2;                                // Pin protocol = NRZ/USART
   TPI->FFCR = 0x100;                            // TPIU packet framing enabled when bit 2 is set.
                                                 // You can use 0x100 (was 0x102) if you only need DWT/ITrtc->monthand not ETM.
                                                 /* Configure PC sampling and exception trace  */
   DWT->CTRL = (prescale << DWT_CTRL_CYCTAP_Pos) // Prescaler for PC sampling
                                                 // 0 = x32, 1 = x512
               | (count << DWT_CTRL_POSTPRESET_Pos) // Postscaler for PC sampling
                                                    // Divider = value + 1
               | (pcsample << DWT_CTRL_PCSAMPLENA_Pos)     // Enable PC sampling
               | (1 << DWT_CTRL_SYNCTAP_Pos)        // Sync packet interval
                                                    // 0 = Off, 1 = Every 2^23 cycles,
                                                    // 2 = Every 2^25, 3 = Every 2^27
               | (ints << DWT_CTRL_EXCTRCENA_Pos)      // Enable exception trace
               | (1 << DWT_CTRL_CYCCNTENA_Pos); // Enable cycle counter

   /* Configure instrumentation trace macroblock */
   ITM->LAR = 0xC5ACCE55;
   ITM->TCR = (1 << ITM_TCR_TraceBusID_Pos) // Trace bus ID for TPIU
              | (1 << ITM_TCR_DWTENA_Pos)   // Enable events from DWT
              | (1 << ITM_TCR_SYNCENA_Pos)  // Enable sync packets
              | (1 << ITM_TCR_ITMENA_Pos);  // Main enable for ITM
   ITM->TER = 0x00;                          // Enable stimulus port 1
   DWT->FUNCTION0 = 0;
   
   switch (param)
   {
      case 3:
         DWT->COMP0 = 0; //(uint32_t)DataPacket;
         DWT->MASK0 = 5;
         DWT->FUNCTION0 = (2 << DWT_FUNCTION_FUNCTION_Pos) // Report data and addr on watchpoint hit
                        | (1 << DWT_FUNCTION_EMITRANGE_Pos);
         break;
      case 4:
         ITM->TER = count;                          // Enable stimulus port 1
         break;
   }
}

// send data out to ITM port
void
itm_printf (const char* fmt, ...)
{
   va_list ap;
   int16_t len, i;
   char outbuf[100];
   char* ptr = outbuf;

   va_start (ap, fmt);
   len = vsprintf (outbuf, fmt, ap);
   va_end (ap);

   for (i = 0; i < len; i++)
      ITM_SendChar ((*ptr++));
}

void
itm_putdata (uint8_t data)
{
    ITM_SendChar (data);
}
