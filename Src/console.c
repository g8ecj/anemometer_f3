
#include "main.h"
#include "stdbool.h"

#include "utils.h"

#include "usbd_cdc_if.h"
#include "anemometer.h"
#include "rtc_backup.h"

#include "math.h"
#include "errno.h"

#include <stdio.h>
#include <sys/unistd.h>
#include <ctype.h>


#define MASH(w, x, y, z)  ((uint32_t) (w << 24) | (uint32_t) (x << 16) | (uint32_t) (y << 8) | (z))
#define RX_BUFFER_LENGTH 50

uint8_t ReceiverBuffer[RX_BUFFER_LENGTH];
uint16_t WritePtr;
uint16_t CNDTR;
uint16_t last_CNDTR;

// enable float implementation of printf
asm (".global _printf_float");

int _write(int file, char *data, int len)
{
   uint8_t status;

   if ((file != STDOUT_FILENO) && (file != STDERR_FILENO))
   {
      errno = EBADF;
      return -1;
   }

   status = CDC_Transmit_FS( (uint8_t *)data, len);
   while (status == USBD_BUSY)
      status = CDC_Transmit_FS( (uint8_t *)data, len);

   return status;

}



// parse a string for decimal, used to get user numeric input
static char *
get_decimal (char *ptr, int32_t * v)
{
   int32_t t = 0;

   while (*ptr >= '0' && *ptr <= '9')
      t = (t * 10) + (*ptr++ - '0');

   // skip over terminator
   ptr++;

   *v = t;
   return ptr;
}

// check a value is within the limits supplied
static bool
check_value (int32_t * var, int32_t value, int32_t lower, int32_t upper)
{

   if ((value < lower) || (value > upper))
      return true;

   *var = value;
   return false;

}

void
Init_Console (void)
{
   WritePtr = 0;
   CNDTR = RX_BUFFER_LENGTH;
   last_CNDTR = RX_BUFFER_LENGTH;

}

// interpret a command from the serial interface
// implements get/set time in form hh:mm:ss
//            get/set date in form dd-mm-yy
//            get/set time correction factor in seconds per day
//            get/set pressure height compensation
// can use any non-numeric for delimiter in time/date strings!
// empty string outputs the currently gathered data
static void
process_command (char* buf, uint8_t len)
{
   uint32_t command = 0;
   uint8_t i, epos = 0;
   int32_t t;
   bool res = false;

   if (len == 0) // display now (empty input!!)
   {
      printf ("Build: %s\n", BUILDDATE);
      return;
   }

   // all commands are at least 4 characters
   if (len < 4)
   {
      sprintf (buf, "help");
   }

   // create hash (in upper case) from input buffer
   for (i = 0; i < 4; i++)
      command = (command << 8) | toupper (buf[i]);

   // look for '=' that signifies setting
   for (; i < len; i++)
   {
      if (buf[i] == '=')
      {
         epos = i; // if equals found then save its position
         buf += i + 1;
         break;
      }
   }

   // decode the command, determine param number from command
   switch (command)
   {
      // setting commands
      case MASH ('D', 'A', 'T', 'E'): // ssid
         // get latest date/time from real time clock
         ReadDateTime ();

         if (epos)
         {
            // parse date day:month:year
            buf = get_decimal (buf, &t);
            res |= check_value (&gDAY, t, 1, 31);
            buf = get_decimal (buf, &t);
            res |= check_value (&gMONTH, t, 1, 12);
            buf = get_decimal (buf, &t);
            res |= check_value (&gYEAR, t, 0, 99);
            if (res)
               printf ("Invalid date\r\n");
            else
            {
               // write back to chip
               WriteDateTime ();
            }
         }
         printf ("Date %02d-%02d-%02d\r\n", (uint8_t)gDAY, (uint8_t)gMONTH, (uint8_t)gYEAR);
         break;

      case MASH ('T', 'I', 'M', 'E'):
         // get latest date/time from real time clock
         ReadDateTime ();

         if (epos)
         {
            // parse time hours:minutes:seconds
            buf = get_decimal (buf, &t);
            res |= check_value (&gHOUR, t, 0, 23);
            buf = get_decimal (buf, &t);
            res |= check_value (&gMINUTE, t, 0, 59);
            buf = get_decimal (buf, &t);
            res |= check_value (&gSECOND, t, 0, 59);
            if (res)
               printf ("Invalid time\r\n");
            else
            {
               // write back to chip
               WriteDateTime ();
            }
         }
         printf ("Time %02d:%02d:%02d\r\n", (uint8_t)gHOUR, (uint8_t)gMINUTE, (uint8_t)gSECOND);
         break;

      case MASH ('A', 'U', 'T', 'O'):

         if (epos)
         {
            buf = get_decimal (buf, &t);
            res |= check_value (&gAuto, t, 0, 5000);
            if (res)
               printf ("Invalid Auto Speed\r\n");
            else
               save_backup_values ();
         }
         printf ("Auto Repeat Rate %ld\r\n", gAuto);
         break;

      case MASH ('A', 'D', 'J', 'U'):
         if (epos)
         {
            bool neg = false;
            // parse time adjustment value
            if (*buf == '-')
            {
               neg = true;
               buf++;
            }
            buf = get_decimal (buf, &t);
            if (neg)
               t = -t;
            res |= check_value (&gAdjustTime, t, -719, 719);
            if (res)
               printf ("Invalid time adjustment\r\n");
            else
               save_backup_values ();
         }
         printf ("Adjust %ld\r\n", gAdjustTime);
         break;

      case MASH ('I', 'D', 'E', 'N'):
         if (epos)
         {
            buf = get_decimal (buf, &t);
            gId = t;
            save_backup_values ();
         }
         printf ("%ld\r\n", gId);
         break;

      case MASH ('B', 'A', 'R', 'K'):
         if (epos)
         {
            buf = get_decimal (buf, &t);
            res |= check_value (&gBarker, t, 2, NumBarkerCodes);
            if (res)
               printf ("Invalid Barker code\r\n");
            else
               save_backup_values ();
         }
         printf ("Barker Code Index %ld Length %d\r\n", gBarker, barkerCodes[gBarker].length);
         break;

      case MASH ('F', 'R', 'E', 'Q'):
         if (epos)
         {
            buf = get_decimal (buf, &t);
            res |= check_value (&gFrequency, t, 20, 50);
            gFrequency *= 1000;
            if (res)
               printf ("Invalid Frequency\r\n");
            else
               save_backup_values ();
         }
         printf ("Frequency %ld KHz\r\n", gFrequency / 1000);
         break;

      case MASH ('A', 'M', 'P', 'L'):
         if (epos)
         {
            buf = get_decimal (buf, &t);
            res |= check_value (&gAmplitude, t, 5000, 32000);
            if (res)
               printf ("Invalid amplitude\r\n");
            else
               save_backup_values ();
         }
         printf ("Amplitude %ld\r\n", gAmplitude);
         break;

      case MASH ('R', 'E', 'S', 'E'):
         HAL_NVIC_SystemReset ();
         break;

      case MASH ('T', 'R', 'A', 'C'):
         if (epos)
         {
            int32_t c = 0, p = 0;
            // parse trace count and print
            buf = get_decimal (buf, &t);
            res |= check_value (&p, t, 0, 7);
            buf = get_decimal (buf, &t);
            res |= check_value (&c, t, 0, 31);
            if (res)
               printf ("Invalid trace value(s)\r\n");
            else
            {
               // count 3; rate = 18MHz, results in 280ksample/s
               // count = 0 turns off PCSample
               DWT_Trace_Setting (p, c);
               printf ("Trace active\r\n");
            }
         }
         break;
      
      case MASH ('D', 'E', 'F', 'A'):
         printf ("setting defaults\r\n");
         load_backup_values (true);
         break;

      case MASH ('H', 'E', 'L', 'P'): // help
         printf ("Commands are: time, date, auto, adjust, ident, barker, reset, trace\r\n ");
         printf ("No '=' or value displays current setting\r\n");
         printf ("e.g. adjust=123\r\n");
         break;

      default:
         printf ("Unknown command \"%s\". Type \"help\"\n", buf);
         break;
   }
}

void
PushRxData (uint8_t *Buf, uint32_t *Len)
{
   uint16_t i;

   for (i = 0; i < *Len; i++)
   {
      ReceiverBuffer[WritePtr++] = *Buf++;
      if (--CNDTR == 0)
      {
         CNDTR = RX_BUFFER_LENGTH;
         WritePtr = 0;
      }
   }
}


int16_t
ReadReceiveBuffer(void)
{
	uint8_t ret = 0;

   if (CNDTR == last_CNDTR)
      return -1;

   ret = ReceiverBuffer[RX_BUFFER_LENGTH - last_CNDTR];
   if (--last_CNDTR == 0)
      last_CNDTR = RX_BUFFER_LENGTH;

	return ret;

}



// get a string from the user with backspace 
void
get_input (void)
{
   int16_t c;
   static uint8_t bcnt = 0;
#define CBSIZE 20
   static char cbuff[CBSIZE];   /* console I/O buffer       */

   while ((c = ReadReceiveBuffer ()) != EOF)
   {
      c &= 0x7f;
      switch ((char) c)
      {
      case 0x03:               // ctl-c
         bcnt = 0;
      case '\r':
// process what is in the buffer
         cbuff[bcnt] = '\0';    // don't include terminator in count
         printf ("\r\n");
         process_command (cbuff, bcnt);
         bcnt = 0;
         break;
      case 0x08:               // backspace
      case 0x7f:               // rubout
         if (bcnt > 0)
         {
            printf ("%c%c%c", 8, 32, 8);
            fflush (NULL);
            bcnt--;
         }
         break;
      default:
         if ((c >= ' ') && (bcnt < CBSIZE))
         {
            cbuff[bcnt++] = c;
            printf ("%c", c); // echo...
            fflush (NULL);
         }
         break;
      }

   }
}


