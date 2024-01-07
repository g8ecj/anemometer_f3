// Source code

// Sample C source to calculate the correlation series with no data wrapping. The two series are x[], and y[] of "n"
// points. The correlation series is calculated for a maximum delay of "maxdelay".

#include <math.h>
#include <stdio.h>



#define n 29

const int x[n] = {1,2,3,4,5,6,7,8,7,6,5,6,7,8,7,6,5,4,3,2,1,5,4,3,2,2,1,2,1};
const int y[n] = {2,2,1,2,1,1,3,2,4,5,6,6,9,6,6,5,6,7,8,7,6,5,4,3,2,5,4,3,1};
int delay, maxdelay = n-1;
#if 0
int
corr1 (void)
{
   int i, j;
   float mx, my, sx, sy, sxy, denom, r;
   float top = 0.0;
   int pos;

   /* Calculate the mean of the two series x[], y[] */
   mx = 0;
   my = 0;
   
   for (i = 0; i < n; i++)
   {
      mx += x[i];
      my += y[i];
   }
   mx /= n;
   my /= n;

   /* Calculate the denominator */
   sx = 0;
   sy = 0;
   for (i = 0; i < n; i++)
   {
      sx += (x[i] - mx) * (x[i] - mx);
      sy += (y[i] - my) * (y[i] - my);
   }
   denom = sqrt (sx * sy);

   /* Calculate the correlation series */
   for (delay = -maxdelay; delay < maxdelay; delay++)
   {
      sxy = 0;
      for (i = 0; i < n; i++)
      {
         j = i + delay;
         if (j < 0 || j >= n)
            continue;
         else
            sxy += (x[i] - mx) * (y[j] - my);
         /* Or should it be (?)
         if (j < 0 || j >= n)
            sxy += (x[i] - mx) * (-my);
         else
            sxy += (x[i] - mx) * (y[j] - my);
         */
      }
      r = sxy / denom;
      if (r > top)
      {
         top = r;
         pos = delay+n;
      }

      /* r is the correlation coefficient at "delay" */
   }
   printf ("Max found at %d with value %f\n", pos, top);
   return pos;
}
#endif

//   If the series are considered circular then the source with the same declarations as above might be
int
corr2 (void)
{

   int i, j;
   float mx, my, sx, sy, sxy, denom, r;
   float top = 0.0;
   int pos;

   /* Calculate the mean of the two series x[], y[] */
   mx = 0;
   my = 0;
#if 0
   for (i = 0; i < n; i++)
   {
      mx += x[i];
      my += y[i];
   }
   mx /= n;
   my /= n;

   /* Calculate the denominator */
   sx = 0;
   sy = 0;
   for (i = 0; i < n; i++)
   {
      sx += (x[i] - mx) * (x[i] - mx);
      sy += (y[i] - my) * (y[i] - my);
   }
   denom = sqrt (sx * sy);
#else
   denom = 1;
#endif
   /* Calculate the correlation series */
   for (delay = -maxdelay; delay < maxdelay; delay++)
   {
      sxy = 0;
      for (i = 0; i < n; i++)
      {
         j = i + delay;
         while (j < 0)
            j += n;
         j %= n;
         sxy += (x[i] - mx) * (y[j] - my);
      }
      r = sxy / denom;
      if (r > top)
      {
         top = r;
         pos = delay+n;
      }

      /* r is the correlation coefficient at "delay" */
   }
   return pos;
}


void
main (void)
{
   int p1, p2;

//   p1 = corr1 ();
   p2 = corr2 ();
   printf ("Max found at %d \n", p2);
   
}
