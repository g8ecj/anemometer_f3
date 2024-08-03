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
Difference for East/West  = 53.92 us = 2.16 cycles @ 40KHz

Sampling at 800KHz allows for 20 samples/cycle so need a total of (cycles + 2.16) * 20
For Barker 3 thats (5 + 2.16) * 20 = 143 samples - allow 400

Sampling at 4000KHz allows for 100 samples/cycle so need a total of (cycles + 2.16) * 100
For Barker 3 thats (5 + 2.16) * 100 = 716 samples - allow 1000

Sampling at 4400KHz allows for 55 samples/cycle so need a total of (cycles + 2.16) * 55
For Barker 3 thats (5 + 2.16) * 55 = 394 samples - allow 1000


800khz = 20
1600khz = 40
3200khz = 80
4000khz = 100