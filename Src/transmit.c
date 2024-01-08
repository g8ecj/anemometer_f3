/*
 * Use a DAC to transmit a Barker code to the transducer
 * Coded such that a '1' is a complete 40KHz cycle and a '0' is a complete cycle but phaser shifter (i.e. inverted) by 180 deg
 *
*/

#include "main.h"
#include "math.h"
#include <stdbool.h>


extern DAC_HandleTypeDef hdac1;
extern TIM_HandleTypeDef htim6;

#define NumBarkerCodes     7
#define MaxBarkerLength    14
typedef struct 
{
   uint8_t length;
   int8_t codes[MaxBarkerLength];
} BarkerLookup;

// number of entries
// +1 = normal phase single cycle
// -1 = inverse phaser (shifted 180 degrees) single cycle
static BarkerLookup barkerCodes[NumBarkerCodes+1] = 
{
   { 2, {+1, -1} },
   { 3, {+1, +1, -1 } },
   { 4, {+1, +1, -1, +1} },
   { 5, {+1, +1, +1, -1, +1} },
   { 7, {+1, +1, +1, -1, -1, +1, -1} },
   { 11,{+1, +1, +1, -1, -1, -1, +1, -1, -1, +1, -1} },
   { 13,{+1, +1, +1, +1, +1, -1, -1, +1, +1, -1, +1, -1, +1} },
   { 10,{+1, +1, +1, +1, +1, +1, +1, +1, +1, +1} }
};


#define FREQUENCY                40000       // 40KHz
#define MAXAMPLITUDE             32000       // near max u16 value
#define SAMPLES_PER_SECOND       800000      // 800KHz
#define SAMPLES_PER_CYCLE        SAMPLES_PER_SECOND / FREQUENCY




static uint16_t TXbuffer[SAMPLES_PER_CYCLE * MaxBarkerLength];
static uint16_t TXLength;
static bool TXBusy;

// set up DMA for generating TX waveform
void
Init_Transmit (void)
{
   HAL_TIM_Base_Start(&htim6);
   HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
   // DAC output to idle state
//   HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 2047);
}

// given a Barker code in the range 0-NumBarkerCodes, fill a buffer and set its length
void
Create_TXBuffer (uint8_t code)
{
   int16_t count = 0, i, value, cycle = 0;
   float t;

   // output as many cycles as code requires
   while (cycle <= barkerCodes[code].length)
   {
      for (i = 0; i < SAMPLES_PER_CYCLE; i++)
      {
         t = (float) i / SAMPLES_PER_SECOND;
         value = MAXAMPLITUDE * sin (FREQUENCY * t * 2 * M_PI);
         value = (value  >> 4) + 2047;
         // see if inverting this cycle
         if (barkerCodes[code].codes[cycle] == 1)
            TXbuffer[count++] = value;
         else if (barkerCodes[code].codes[cycle] == -1)
            TXbuffer[count++] = -value;
      }
      cycle++;
   }
   TXLength = count;
}

// transmit the buffer previously filled
void
Send_TXBuffer (void)
{
   TXBusy = true;
   HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_2, (uint32_t*)TXbuffer, TXLength, DAC_ALIGN_12B_R);
}

void
HAL_DACEx_ConvCpltCallbackCh2(DAC_HandleTypeDef* hdac)
{
//   HAL_DAC_Stop_DMA(hdac, DAC_CHANNEL_2);
   // DAC output to idle state
//   HAL_DAC_Start(hdac, DAC_CHANNEL_2);
   HAL_DAC_SetValue(hdac, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 2047);

   TXBusy = false;
}