/*
 * sensors.c  –  Task 1: Sensor API implementations
 */

#include <stdlib.h>
#include "sensors.h"

int getTemperature( void )
{
    return 10 + rand() % 81;    /* [10, 90] */
}

int getPressure( void )
{
    return 2 + rand() % 9;      /* [2, 10]  */
}

int getHeight( void )
{
    return 100 + rand() % 901;  /* [100, 1000] */
}
