
#include "main.h"

#include "app_main.h"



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
   Create_TXBuffer (4);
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

   HAL_Delay (50);
}
