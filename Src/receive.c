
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
#define ADC_BUFFER_LENGTH  1000

const ANALOGPORT ADCMap [NUMADCPORTS] = 
{
   {&hadc1, ADC_CHANNEL_1},
   {&hadc2, ADC_CHANNEL_5},
   {&hadc3, ADC_CHANNEL_5},
   {&hadc4, ADC_CHANNEL_5},
};


uint16_t RXBuffer[NUMADCPORTS][ADC_BUFFER_LENGTH];
bool complete = false;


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
   HAL_UART_Transmit (&huart3, (uint8_t *)"0 0 0 0\n\n\n", 10, 1000);
}
