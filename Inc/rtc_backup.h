//---------------------------------------------------------------------------
// Copyright (C) 2013 Robin Gilks
//
//
//  eeprommap.h   -   All the variables that are in eeprom are declared here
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

#ifndef _EEPROMMAP_H_
#define _EEPROMMAP_H_

#include <stdint.h>
#include <stdbool.h>

extern int32_t gSECOND;
extern int32_t gMINUTE;
extern int32_t gHOUR;
extern int32_t gDAY;
extern int32_t gMONTH;
extern int32_t gYEAR;
extern int32_t gTimeCal;

uint32_t DWT_micros(void);
void DWT_Delay(uint32_t us);

void load_backup_values (bool flag);
void save_backup_values (void);
HAL_StatusTypeDef ReadDateTime (void);
HAL_StatusTypeDef WriteDateTime (void);
void rtc_init (void);
void run_rtc (void);
uint32_t RTC_Uptime (void);
void RTC_LSEcalibration (int16_t LSEcalibrationvalue);

#endif
