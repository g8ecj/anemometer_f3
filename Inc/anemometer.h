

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

#define MaxBarkerLength    26
#define NumBarkerCodes     10



#define FREQUENCY                40000       // 40KHz
#define MAXAMPLITUDE             25000       // near max u16 value - avoids clipping
#define SAMPLES_PER_SECOND       DAC_SPS     // 1000KHz
#define SAMPLES_PER_CYCLE        SAMPLES_PER_SECOND / FREQUENCY
#define MAX_TX_BUFFER            SAMPLES_PER_CYCLE * MaxBarkerLength

#define RXTXratio (ADC_SPS / DAC_SPS)

typedef struct 
{
   uint8_t length;
   int8_t codes[MaxBarkerLength];
} BarkerLookup;

extern const BarkerLookup barkerCodes[];
extern DAC_HandleTypeDef hdac;
extern IWDG_HandleTypeDef hiwdg;

extern int32_t gAuto, gBarker, gAdjustTime, gId, gFrequency, gAmplitude;


#endif //__ANEMOMETER_H

