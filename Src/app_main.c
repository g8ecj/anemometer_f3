
#include "main.h"

#include "app_main.h"
#include "anemometer.h"



void
app_init (void)
{
   Init_Console ();
   Init_Transmit ();
   Init_Receive ();
}

void
app_main (void)
{
   get_input ();

   bool waiting;
   waiting = true;
   Create_TXBuffer (gBarker);
   Start_Receive ();
   Send_TXBuffer ();
   while (waiting)
   {
      if (Receive_Complete ())
      {
         Receive_Process ();
         // print_buffers ();
         waiting = false;
      }
   }
   
   HAL_IWDG_Refresh (&hiwdg);
   HAL_Delay (gAuto);
}
