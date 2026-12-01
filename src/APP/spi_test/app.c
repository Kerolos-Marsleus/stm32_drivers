#include "app.h"
#include "rcc.h"
#include "spi.h"
#include <stddef.h>


void APP_vInit(void){
    (void)SPI_enuInit();
}

void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}