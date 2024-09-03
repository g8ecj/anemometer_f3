A few notes about timing of signals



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
Receive uses a single channel o each of 4 seperate ADC sampling at 4MHz, all using DMA. 
   These inputs are used to correlate against the transmit signal to determine delay
Phase comparator uses 4 capture timers that records zero crossings at 36MHz, all using DMA

