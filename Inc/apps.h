
#include "stdbool.h"


void Init_Transmit (void);
void Create_TXBuffer (uint8_t code);
void Send_TXBuffer (void);

void Init_Receive (void);
void Start_Receive (void);
bool Receive_Complete (void);
void print_buffers (void);

void Receive_Process (void);



