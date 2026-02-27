
A few notes about hardware for the anemometer.

CPU choice:
   stm32f303rc
   Cortex M4 with hardware floating point, 256Kbytes FLASH and 48Kbytes RAM
   1 dual channel DAC
   4 independent ADC each with multiple channels
   6 timers
      DAC triggered from TIM6 running at 1MHz
      ADCs triggered from TIM2 running at 4MHz
      Input capture (measuring between edges) TIM1+TIM3 and TIM8+TIM15 using 36MHz clock
   1 USB for configuration and diagnostic colsole
   1 USART for debug output via 
   1 SPI for connection to LoRa module reporting results
   1 I2C for AGC control
   1 DWT realtime Trace
   1 RTC for accurate clock and 20x32 bit battery backed memories

Analog Transmit
   AD825 fast video opamps in bridge using 20v supply derived from boost converter to directly drive emitter

Analog Receive
   AD8032 using cascade amplifier - degree of gain yet to be determined

AGC
   CAT5171 I2C controlled Digital Potentiometer between receive gain stages to prevent saturation

Phase Comparator
   TS3011 Precision comparators
   74HC74 D type flip flops feeding into CPU input capture timers


A few notes about timing of signals (Values rounded for clarity)

Speed of sound in air at 20C is 343 m/s
1 kph = 0.278 m/s;     150 kph = 41.67 m/s


                                         TX
                                          |
                                       /  |  \
                                     /    |    \
                                   /      |      \
                                 /        |        \
                               /          |          \
                             /            |100mm       \
                           /              |              \
                         /                |                \
                       /                  |                  \
                     /                    |                    \
                   /                      |                      \
                 /                        |                        \
               /        75mm              |         75mm             \
            RX West                     centre                     RX East

Distance TX to RX on hypotenuse is 125mm
Time of Flight for 125mm   = 0.125 / 343  = 364.43 us

Distance offset across base
Time of Flight for 75mm    = 0.075 / 343  = 218.66 us

Time of flight with added 1 kph wind from centre to East and centre to West
0.075 / (343 + 0.278) = 218.48 us
0.075 / (343 - 0.278) = 218.84 us
Difference for East/West  = 0.354 us = 0.014 (5 degrees) of a single cycle @ 40KHz

Time of flight with added 150 kph wind from centre to East and centre to West
0.075 / (343 + 41.67) = 194.97 us
0.075 / (343 - 41.67) = 248.90 us
Difference for East/West  = 53.92 us ~= 60us == 240 samples @ 4M

For Barker 3 thats (5 * 100) + 240  = 740 samples - allow 800 in buffer

STM32F303RCT6 CPU chosen with 1 DAC and 4 seperate ADC so they can all DMA simultaneously. 
Also has enough capture timers to do 4 phase comparisons. Uses 9 DMA channels in all.


Transmit uses DAC to generate a sinsoidal waveform @ 40KHz by oversampling at 1MHz using DMA
Receive uses a single channel on each of 4 seperate ADC sampling at 4MHz, all using DMA. 
   These inputs are used to correlate against the transmit signal to determine delay
Phase comparator uses 4 capture timers that records zero crossings at 36MHz, all using DMA

