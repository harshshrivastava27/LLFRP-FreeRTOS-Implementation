/*
 * sensors.h  –  Task 1: Sensor API declarations
 *
 * Three simulated sensor readings with random values in specified ranges.
 */

#ifndef SENSORS_H
#define SENSORS_H

/* Returns a random temperature in [10, 90] degrees C */
int getTemperature( void );

/* Returns a random pressure in [2, 10] bar */
int getPressure( void );

/* Returns a random height in [100, 1000] metres */
int getHeight( void );

#endif /* SENSORS_H */
