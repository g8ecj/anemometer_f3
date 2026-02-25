

#ifndef __ANEMOMETER_H
#define __ANEMOMETER_H



#if defined MIN
#undef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#if defined MAX
#undef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif


#define NUMADCPORTS        4
#define ADC_BUFFER_LENGTH  800

#define NumBarkerCodes     10
#define MaxBarkerLength    26


typedef struct 
{
   uint8_t length;
   int8_t codes[MaxBarkerLength];
} BarkerLookup;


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
};


#define FREQUENCY                40000       // 40KHz
#define MAXAMPLITUDE             25000       // near max u16 value - avoids clipping
#define SAMPLES_PER_SECOND       DAC_SPS     // 1000KHz
#define SAMPLES_PER_CYCLE        SAMPLES_PER_SECOND / FREQUENCY
#define MAX_TX_BUFFER            SAMPLES_PER_CYCLE * MaxBarkerLength

#define RXTXratio (ADC_SPS / DAC_SPS)

extern DAC_HandleTypeDef hdac;
extern IWDG_HandleTypeDef hiwdg;

extern int32_t gAuto, gBarker, gAdjustTime, gId, gFrequency, gAmplitude;


#endif

