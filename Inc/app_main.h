
#include "stdbool.h"

void app_init (void);
void app_main (void);
void Init_Console (void);
void get_input (void);


void Init_Transmit (void);
void Create_TXBuffer (uint8_t code);
void Send_TXBuffer (void);

void Init_Receive (void);
void Start_Receive (void);
bool Receive_Complete (void);
void print_buffers (void);

void Receive_Process (void);



