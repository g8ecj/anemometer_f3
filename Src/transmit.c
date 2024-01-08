/*
 * Use a DAC to transmit a Barker code to the transducer
 * Coded such that a '1' is a complete 40KHz cycle and a '0' is a complete cycle but phaser shifter (i.e. inverted) by 180 deg
 *
*/

#include "main.h"
#include "math.h"


typedef struct 
{
   uint8_t length;
   uint8_t codes[14];
} BarkerLookup;

#define NumBarkerCodes     7
// number of entries
// +1 = normal phase single cycle
// -1 = inverse phaser (shifted 180 degrees) single cycle
static BarkerLookup barkerCodes[NumBarkerCodes] = 
{
   { 2, {+1, -1} },
   { 3, {+1, +1, -1 } },
   { 4, {+1, +1, -1, +1} },
   { 5, {+1, +1, +1, -1, +1} },
   { 7, {+1, +1, +1, -1, -1, +1, -1} },
   { 11,{+1, +1, +1, -1, -1, -1, +1, -1, -1, +1, -1} },
   { 13,{+1, +1, +1, +1, +1, -1, -1, +1, +1, -1, +1, -1, +1} }
};


#define FREQUENCY                40000       // 40KHz
#define MAXAMPLITUDE             32000       // near max u16 value
#define SAMPLES_PER_SECOND       800000      // 800KHz
#define SAMPLES_PER_CYCLE        SAMPLES_PER_SECOND / FREQUENCY




uint8_t TXbuffer[200];

void
Create_TXBuffer (uint8_t code)
{
   int16_t count, i, value, cycle = 0;
   float t;

   // output as many cycles as code requires
   while (cycle <= barkerCodes[code].length)
   {
      count = 0;
      for (i = 0; i < SAMPLES_PER_CYCLE; i++)
      {
         t = (float) i / SAMPLES_PER_SECOND;
         value = MAXAMPLITUDE * sin (FREQUENCY * t * 2 * M_PI);
         // see if inverting this cycle
         if (barkerCodes[code].codes[cycle] == 1)
            TXbuffer[count++] = value;
         else if (barkerCodes[code].codes[cycle] == -1)
            TXbuffer[count++] = -value;
      }
      cycle++;
   }
}
