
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

extern TIM_HandleTypeDef htim2;
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern ADC_HandleTypeDef hadc4;
extern UART_HandleTypeDef huart3;

typedef struct
{
   ADC_HandleTypeDef * port;
   uint32_t channel;
} ANALOGPORT;

#define NUMADCPORTS        4
#define ADC_BUFFER_LENGTH  500

const ANALOGPORT ADCMap [NUMADCPORTS] = 
{
   {&hadc1, ADC_CHANNEL_1},
   {&hadc2, ADC_CHANNEL_5},
   {&hadc3, ADC_CHANNEL_5},
   {&hadc4, ADC_CHANNEL_5},
};

const char hex[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

uint16_t RXBuffer[ADC_BUFFER_LENGTH][NUMADCPORTS];
bool complete = false;




void
Init_Receive (void)
{
#if 0
   ADC_ChannelConfTypeDef sConfig;
   uint8_t i;

   for (i = 0; i < NUMADCPORTS; i++)
   {
      sConfig.Channel = ADCMap[i].channel;
      sConfig.Rank = 1;
      sConfig.SingleDiff = ADC_SINGLE_ENDED;
      sConfig.SamplingTime = ADC_SAMPLETIME_19CYCLES_5;
      sConfig.OffsetNumber = ADC_OFFSET_NONE;
      sConfig.Offset = 0;
      if (HAL_ADC_ConfigChannel (ADCMap[i].port, &sConfig) != HAL_OK)
         Error_Handler ();

   }
#endif   
}

void
Start_Receive (void)
{
   uint8_t i;

   complete = false;
   // stop trigger so we can start everyone together
   HAL_TIM_Base_Stop (&htim2);

   for (i = 0; i < NUMADCPORTS; i++)
   {
      memset (RXBuffer[i], 0, ADC_BUFFER_LENGTH);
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


void
print_buffers (void)
{
   #define printLength 500
   #define lineLength  100

   uint8_t printBuffer[lineLength + 10];
   uint16_t bufPtr = 0, i, j;
   uint16_t x;

   for (i = 0; i < NUMADCPORTS; i++)
   {
      sprintf((char *)printBuffer, "\n\nBuffer %d\n", i);
      HAL_UART_Transmit (&huart3, printBuffer, 11, 1000);

      for (j = 0; j < ADC_BUFFER_LENGTH; j++)
      {
         x = RXBuffer[j][i];
         sprintf((char *)printBuffer + bufPtr, "%d ", x);
         bufPtr += 6;
         if (bufPtr >= lineLength)
         {
            printBuffer[bufPtr++] = '\n';
            HAL_UART_Transmit (&huart3, printBuffer, bufPtr, 1000);
            bufPtr = 0;
         }
      }
   }
   if (bufPtr)
         HAL_UART_Transmit (&huart3, printBuffer, bufPtr, 1000);
}


