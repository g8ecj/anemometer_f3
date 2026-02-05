//---------------------------------------------------------------------------
// Copyright (C) 2013 Robin Gilks
//
//
//  eeprommap.c   -   All the variables that are in eeprom are declared here
//
//  History:   1.0 - First release. 
//
//    This program is free software; you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation; either version 2 of the License.
//
//    This program is distributed in the hope that it will be useful,
//    but WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with this program; if not, write to the Free Software
//    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

// include files

#include "main.h"

#include "rtc_backup.h"

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>


// these variables are all in one place so that if another is added, we don't 
// loose the existing value provided new stuff is *ALWAYS* added to the end


extern RTC_HandleTypeDef hrtc;


volatile uint32_t SecondsSinceStart;

// values I'll want to back up
int32_t gAuto;
int32_t gBarker;
int32_t gAdjustTime;
int32_t gId;
int32_t gFrequency;
int32_t gAmplitude;
// no need to back these up provided I have VBat connected to a coin cell
int32_t gSECOND;
int32_t gMINUTE;
int32_t gHOUR;
int32_t gDAY;
int32_t gMONTH;
int32_t gYEAR;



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


typedef struct
{
   int32_t *value;
   int32_t defval;
} Vars;

   
// where in the RTC backup area I'm going to store stuff
enum regoffsets
{
   regValidator,
   regAuto,
   regBarker,
   regAdjustTime,
   regId,
   regFrequency,
   regAmplitude,
   regTimeCal,
// no need to back these up provided I have VBat connected to a coin cell
   regYEAR,
   regMONTH,
   regDAY,
   regHOUR,
   regMINUTE,
   regSECOND,
   regVarNum
};




// map the variables by enum, reserve a position for the validator
const Vars variables[regVarNum] = {
   {NULL},
   {&gAuto, 50},
   {&gBarker, 2},
   {&gAdjustTime, 0},
   {&gId, 1234},
   {&gFrequency, 40000},
   {&gAmplitude, 25000},
   {&gYEAR, 26},
   {&gMONTH, 1},
   {&gDAY, 1},
   {&gHOUR, 12},
   {&gMINUTE, 30},
   {&gSECOND, 0},
};




uint32_t DWT_Delay_Init (void);

// Lookup table holding the length of each month for a non-leap year
const uint8_t dm[12] = 
{
   31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

extern TIM_HandleTypeDef htim2;


void
HAL_TIM_PeriodElapsedCallback (TIM_HandleTypeDef* htim)
{
   if (htim == &htim2)
      SecondsSinceStart++;
}


void
rtc_init (void)
{
   // check clock started OK
   if (DWT_Delay_Init () == 0)
      ReadDateTime ();
   HAL_TIM_Base_Start_IT (&htim2);
   SecondsSinceStart = 1;
}


void
run_rtc (void)
{
// nothing to do here!!
}


#ifdef STM32F103xB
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
#endif


// look at RTC backup as 20 32 bit values. We only need to save just over half that many (plus the validation key)
// Check if Key stored in BackUp register0: If it is what we expect then OK otherwise initialise the whole RTC backup register set
// Read the Back Up Register Data
void
save_backup_values (void)
{
   uint8_t i;
   // Write Back Up Register 1 Data
   HAL_PWR_EnableBkUpAccess ();
   // Write real or default data from 1 (eDN_LIMIT_HI) to 10 (eMOTORRUN)
   for (i = regAuto; i <= regId; i++)
      HAL_RTCEx_BKUPWrite (&hrtc, i, (int32_t) *variables[i].value);
   // mark as OK
   HAL_RTCEx_BKUPWrite (&hrtc, RTC_BKP_DR0, 0xCAFEBABE);
   HAL_PWR_DisableBkUpAccess ();
}

// load saved values, default if bad key or override
void
load_backup_values (bool flag)
{
   uint8_t i;
   uint32_t key = HAL_RTCEx_BKUPRead (&hrtc, RTC_BKP_DR0);
   if (flag)
      key = 0;

   // if we don't have decent set of values then load defaults
   for (i = regAuto; i < regVarNum - 1; i++)
   {
      if (key != 0xCAFEBABE)
      {
         HAL_PWR_EnableBkUpAccess ();
         HAL_RTCEx_BKUPWrite (&hrtc, i, (int32_t) variables[i].defval);
         HAL_PWR_DisableBkUpAccess ();
      }
      *variables[i].value = HAL_RTCEx_BKUPRead (&hrtc, i);
   }
   // if key not set correctly then set it after loading defaults & set date/time
   if (key != 0xCAFEBABE)
   {
      HAL_PWR_EnableBkUpAccess ();
      HAL_RTCEx_BKUPWrite (&hrtc, RTC_BKP_DR0, 0xCAFEBABE);
      HAL_PWR_DisableBkUpAccess ();
      WriteDateTime ();
   }
}

/**
  * @brief  Sets the new correction values for smooth calibration into RTC_CALR, fixed for calibration period of 32s
  * @param  calibration value -511...+512 for calculating CALP, CALM[8..0] in ppm == about 3ppm per second per day
  * @retval none
  */
void
RTC_LSEcalibration (int16_t LSEcalibrationvalue)
{
   // reset old value
   HAL_RTCEx_SetSmoothCalib (&hrtc, RTC_SMOOTHCALIB_PERIOD_32SEC, RTC_SMOOTHCALIB_PLUSPULSES_RESET, 0);

   if (LSEcalibrationvalue > 0)
   {
      if (HAL_RTCEx_SetSmoothCalib (&hrtc, RTC_SMOOTHCALIB_PERIOD_32SEC, RTC_SMOOTHCALIB_PLUSPULSES_SET,
                                    (uint32_t) (512 - LSEcalibrationvalue)) != HAL_OK)
         Error_Handler ();
   }
   else
   {
      if (HAL_RTCEx_SetSmoothCalib (&hrtc, RTC_SMOOTHCALIB_PERIOD_32SEC, RTC_SMOOTHCALIB_PLUSPULSES_RESET,
                                    (uint32_t) abs (LSEcalibrationvalue)) != HAL_OK)
         Error_Handler ();
   }
}



HAL_StatusTypeDef
ReadDateTime (void)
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

   gSECOND = stime.Seconds;
   gMINUTE = stime.Minutes;
   gHOUR = stime.Hours;
   gDAY = sdate.Date;
   gMONTH = sdate.Month;
   gYEAR = sdate.Year;
#endif
   return ret;
}

HAL_StatusTypeDef
WriteDateTime (void)
{
   HAL_StatusTypeDef ret = HAL_OK;

#ifdef STM32F103xB
   uint32_t epoch;
   epoch = calendar_to_epoch (calendartime);
   ret = HAL_WriteRTCSeconds(&hrtc, epoch);
#else
   RTC_DateTypeDef sdate;
   RTC_TimeTypeDef stime;
   HAL_PWR_EnableBkUpAccess ();

   sdate.Date = gDAY;
   sdate.Month = gMONTH;
   sdate.Year = gYEAR;
   sdate.WeekDay = 0;
   stime.Seconds = gSECOND;
   stime.Minutes = gMINUTE;
   stime.Hours = gHOUR;
   stime.TimeFormat = RTC_HOURFORMAT12_AM;
   stime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
   stime.StoreOperation = RTC_STOREOPERATION_RESET;
   ret |= HAL_RTC_SetDate (&hrtc, &sdate, RTC_FORMAT_BIN);
   ret |= HAL_RTC_SetTime (&hrtc, &stime, RTC_FORMAT_BIN);
   HAL_PWR_DisableBkUpAccess ();
#endif

   return ret;
}


uint32_t
RTC_Uptime (void)
{
   return SecondsSinceStart;
}

