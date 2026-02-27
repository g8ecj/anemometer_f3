

#include "main.h"

#include "anemometer.h"



//  1 = normal phase single cycle
// -1 = inverse phaser (shifted 180 degrees) single cycle
//  0 = silence (i.e. gap) for single cycle
const BarkerLookup barkerCodes[NumBarkerCodes] = 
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
};




