
/*
 *
 * Use all 4 ADCs to DMA data into buffers until buffers full
 * Triggered off Timer 2
*/

#include "main.h"
#include "math.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "usbd_cdc_if.h"
#include "anemometer.h"

extern TIM_HandleTypeDef htim2;
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern ADC_HandleTypeDef hadc4;
extern UART_HandleTypeDef huart3;

extern uint16_t TXbuffer[];
extern uint16_t TXLength;

typedef struct
{
   ADC_HandleTypeDef * port;
   uint32_t channel;
} ANALOGPORT;


const ANALOGPORT ADCMap [NUMADCPORTS] = 
{
   {&hadc1, ADC_CHANNEL_1},         // PA0 - north
   {&hadc2, ADC_CHANNEL_5},         // PC4 - south
   {&hadc3, ADC_CHANNEL_5},         // PB13 - east
   {&hadc4, ADC_CHANNEL_5},         // PB15 - west
};


uint16_t RXBuffer[NUMADCPORTS][ADC_BUFFER_LENGTH];
bool complete = false;
float zero_level;
float rx_float[ADC_BUFFER_LENGTH];
float correlated_result[ADC_BUFFER_LENGTH + MAX_TX_BUFFER];
float result[NUMADCPORTS];
uint16_t offset[NUMADCPORTS];
uint16_t rx_average;

float tx_float[MAX_TX_BUFFER];

void
Init_Receive (void)
{
   ADC_ChannelConfTypeDef sConfig;
   uint8_t i;

   for (i = 0; i < NUMADCPORTS; i++)
   {
      sConfig.Channel = ADCMap[i].channel;
      sConfig.Rank = 1;
      sConfig.SingleDiff = ADC_SINGLE_ENDED;
      sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
      sConfig.OffsetNumber = ADC_OFFSET_NONE;
      sConfig.Offset = 0;
      if (HAL_ADC_ConfigChannel (ADCMap[i].port, &sConfig) != HAL_OK)
         Error_Handler ();

   }
}

void
Start_Receive (void)
{
   uint8_t i;

   complete = false;
   // stop trigger so we can start everyone together
   HAL_TIM_Base_Stop (&htim2);

   memset (RXBuffer, 0, ADC_BUFFER_LENGTH * NUMADCPORTS * sizeof (uint16_t));
   for (i = 0; i < NUMADCPORTS; i++)
   {
      // start ADC on the correct port
      if (HAL_ADC_Start_DMA (ADCMap[i].port, (uint32_t*) RXBuffer[i], ADC_BUFFER_LENGTH) != HAL_OK)
         Error_Handler ();
   }
   // start the trigger timer
   HAL_TIM_Base_Start (&htim2);

}


void
HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
   static uint8_t dmaMap = 0;

   if (hadc == &hadc1)
         dmaMap |= 1;
   if (hadc == &hadc2)
         dmaMap |= 2;
   if (hadc == &hadc3)
         dmaMap |= 4;
   if (hadc == &hadc4)
         dmaMap |= 8;

   __asm("NOP");
   // check if all 4 ADC completed
   if (dmaMap == (1<<NUMADCPORTS)-1)
   {
      dmaMap = 0;
      complete = true;
   }

}


bool
Receive_Complete (void)
{

   return complete;
}


// int16 -> float, also move data to zero_level. see if we need to scale it?
int16_t
preprocess (uint16_t* raw, float* out, float zero_level, uint16_t len)
{
   uint16_t i;

   for (i = 0; i < len; i++)
   {
      out[i] = ((float) raw[i] - zero_level);
   }
   return len;
}


uint16_t
correlation (float* sig1, int len1, float* sig2, int len2, float* out)
{
   int len = len1 + len2;
   for (int i = 0; i < len; i++)
   {
      int32_t start2 = MAX (0, (len2 - i));
      int32_t end2 = MIN (len2, (len2 - (i - len1)));
      int32_t start1 = MAX (0, (i - len2));
      float sum = 0;
      for (int n = start2; n < end2; n++)
         sum += sig1[start1++] * sig2[n];
      out[i] = sum;
   }
   return len;
}


void
Receive_Process (void)
{
   int16_t i, j, idx, len;
   uint32_t tickstart;
   
   tickstart = HAL_GetTick();

   // only need to preprocess TX once!
   preprocess (TXbuffer, tx_float, 2047, TXLength);

   // start by getting the signal levels for all 4 sensors
   for (idx = 0; idx < NUMADCPORTS; idx++)
   {
      // find zero level for RX data and resample down to same as TX sample rate
      zero_level = 0;
      for (i = 0; i < ADC_BUFFER_LENGTH; i += RXTXratio)
      {
         rx_average = 0;
         for (j = 0; j < RXTXratio; j++)
            rx_average += RXBuffer[idx][i];
         zero_level += RXBuffer[idx][i];
         rx_average /= RXTXratio;
         RXBuffer[idx][i/RXTXratio] = rx_average;
      }
      zero_level /= ADC_BUFFER_LENGTH;
      // convert to float and set centre (zero) level;
      preprocess (RXBuffer[idx], rx_float, zero_level, ADC_BUFFER_LENGTH);
      // run correlation of each direction against the transmitted signal
      len = correlation (rx_float, ADC_BUFFER_LENGTH/RXTXratio, tx_float, TXLength, correlated_result);
      result[idx] = 0;
      offset[idx] = 0;
      for (i = 0; i < len; i++)
      {
         if (correlated_result[i] > result[idx])
         {
            result[idx] = correlated_result[i];
            offset[idx] = i;
         }
      }
   }
#define lineLength 100

   uint8_t printBuffer[lineLength + 10];

   for (j = 0; j < NUMADCPORTS; j++)
   {
      sprintf ((char*) printBuffer, "Direction %d Max %.2f at %d\n", j, result[j], offset[j]);
      HAL_UART_Transmit (&huart3, printBuffer, strlen ((char*) printBuffer), 1000);
   }
      sprintf ((char*) printBuffer, "Time %ld\n", HAL_GetTick() - tickstart);
      HAL_UART_Transmit (&huart3, printBuffer, strlen ((char*) printBuffer), 1000);

}

void
print_buffers (void)
{
#define lineLength 100

   uint8_t printBuffer[lineLength + 10];
   uint16_t j;

   for (j = 0; j < ADC_BUFFER_LENGTH; j++)
   {
      sprintf ((char*) printBuffer, "%d %d %d %d %d\n", (j + 1), RXBuffer[0][j], RXBuffer[1][j], RXBuffer[2][j], RXBuffer[3][j]);
      HAL_UART_Transmit (&huart3, printBuffer, strlen ((char*) printBuffer), 1000);
   }
   HAL_UART_Transmit (&huart3, (uint8_t *)"\n\n\n", 3, 1000);
}
