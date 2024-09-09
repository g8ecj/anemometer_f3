/*
 * Use a DAC to transmit a Barker code to the transducer
 * Lookup table coded such that a '1' is a complete 40KHz cycle and a '-1' is a complete cycle but phase shifter (i.e. inverted) by 180 deg
 * A table value of '0' skips a cycle
 *
*/

#include "main.h"
#include "math.h"
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "anemometer.h"


extern DAC_HandleTypeDef hdac1;
extern TIM_HandleTypeDef htim6;
extern UART_HandleTypeDef huart3;

typedef struct 
{
   uint8_t length;
   int8_t codes[MaxBarkerLength];
} BarkerLookup;

// number of entries
//  1 = normal phase single cycle
// -1 = inverse phaser (shifted 180 degrees) single cycle
//  0 = silence (i.e. gap) for single cycle
static BarkerLookup barkerCodes[NumBarkerCodes] = 
{
/* 0 */   { 2, { 1, -1} },
/* 1 */   { 3, { 1,  1, -1 } },
/* 2 */   { 4, { 1,  1, -1,  1} },
/* 3 */   { 5, { 1,  1,  1, -1,  1} },
/* 4 */   { 7, { 1,  1,  1, -1, -1,  1, -1} },
/* 5 */   { 11,{ 1,  1,  1, -1, -1, -1,  1, -1, -1,  1, -1} },
/* 6 */   { 13,{ 1,  1,  1,  1,  1, -1, -1,  1,  1, -1,  1, -1,  1} },
         // not a barker code 5T + 15Z + 5T
/* 7 */   { 25,{ 1,  1,  1,  1,  1, 
          0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  
          1,  1,  1,  1,  1} },
         // 10T + 30Z + 10T
/* 8 */   { 50,{ 1,  1,  1,  1,  1, 1,  1,  1,  1,  1, 
          0,  0,  0,  0,  0, 0,  0,  0,  0,  0,  
          0,  0,  0,  0,  0, 0,  0,  0,  0,  0,  
          0,  0,  0,  0,  0, 0,  0,  0,  0,  0, 
          1,  1,  1,  1,  1, 1,  1,  1,  1,  1 } },
/*end*/   { 1, {0} },
};


#define FREQUENCY                40000       // 40KHz
#define MAXAMPLITUDE             25000       // near max u16 value - avoids clipping
#define SAMPLES_PER_SECOND       DAC_SPS     // 1000KHz
#define SAMPLES_PER_CYCLE        SAMPLES_PER_SECOND / FREQUENCY
#define MAX_TX_BUFFER            SAMPLES_PER_CYCLE * MaxBarkerLength
#define RXTXratio (ADC_SPS / DAC_SPS)



uint16_t TXbuffer[MAX_TX_BUFFER];
uint16_t TXLength;

float tx_float[MAX_TX_BUFFER * (ADC_SPS / DAC_SPS)];
uint16_t tx_float_length;

// set up DMA for generating TX waveform
void
Init_Transmit (void)
{
   HAL_TIM_Base_Start(&htim6);
   HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
   // DAC output to idle state
   HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 2047);
}

// given a Barker code in the range 0-NumBarkerCodes, fill a buffer and set its length
void
Create_TXBuffer (uint8_t code)
{
   int16_t count = 0, value, i, cycle = 0;
   float t;

   // output as many cycles as code requires
   while (cycle < barkerCodes[code].length)
   {
      for (i = 0; i < SAMPLES_PER_CYCLE; i++)
      {
         t = (float) i / SAMPLES_PER_SECOND;
         value = MAXAMPLITUDE * sin (FREQUENCY * t * 2 * M_PI);
         // inverts if -1; silence if 0
         // scale to 12 bits; add 'zero' offset
         TXbuffer[count++] = ((value * barkerCodes[code].codes[cycle])  >> 4) + 2047;
      }
      cycle++;
   }
   TXbuffer[count++] = 2047;
   TXbuffer[count++] = 2047;
   TXbuffer[count++] = 2047;
   TXLength = count;

   cycle = 0;
   count = 0;
   // output as many cycles as code requires
   while (cycle < barkerCodes[code].length)
   {
      for (i = 0; i < SAMPLES_PER_CYCLE* RXTXratio; i++)
      {
         t = (float) i / SAMPLES_PER_SECOND;
         value = MAXAMPLITUDE * sin (FREQUENCY * t * 2 * M_PI);
         // inverts if -1; silence if 0
         // scale to 12 bits; add 'zero' offset
         tx_float[count++] = (value * barkerCodes[code].codes[cycle]);
      }
      cycle++;
   }
   tx_float_length = count;


}


// transmit the buffer previously filled
void
Send_TXBuffer (void)
{
#if 0
   #define lineLength 100

   uint8_t printBuffer[lineLength + 10];
   uint16_t j;

   for (j = 0; j < TXLength; j++)
   {
      sprintf ((char*) printBuffer, "%d %d \n", (j + 1), TXbuffer[j]);
      HAL_UART_Transmit (&huart3, printBuffer, strlen ((char*) printBuffer), 1000);
   }
#else
   HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_2, (uint32_t*)TXbuffer, TXLength, DAC_ALIGN_12B_R);
#endif
}

void
HAL_DACEx_ConvCpltCallbackCh2 (DAC_HandleTypeDef* hdac)
{
#if 0
   // clean up DMA
   HAL_DAC_Stop_DMA (hdac, DAC_CHANNEL_2);
   // DAC output to idle state
   HAL_DAC_Start (hdac, DAC_CHANNEL_2);
   HAL_DAC_SetValue (hdac, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 2047);
#endif   
}

