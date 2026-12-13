#ifndef TEMP_H
#define TEMP_H

#include <stdint.h>

/* ==========================================================================
 * Member 3 Contract — LM35 ADC & Temperature Alarm Module (temp.c)
 * Hardware: PE3 (ADC0 channel AIN0), LM35 analog output (10 mV / deg C)
 *
 * Temperature Representation:
 *   Tenths of a degree Celsius as signed int16_t (e.g., 275 == 27.5 deg C).
 *   At 3.3 V VREF and 12-bit ADC (0..4095):
 *     temp_c_x10 = (int16_t)(((uint32_t)adc_avg * 3300UL + 2047UL) / 4095UL);
 * ========================================================================== */

/* Configure ADC0 (PE3 / AIN0), set initial limit, and reset alarm state to 0. */
void Temp_Init(int16_t default_limit_c);

/* Sample ADC0 (averaging multiple samples to reject noise) and return
 * room temperature in tenths of deg C (e.g., 275 for 27.5 deg C). */
int16_t Temp_ReadCelsiusX10(void);

/* Update the whole-number temperature threshold in deg C (e.g., 30). */
void Temp_SetLimit(int16_t limit_c);

/* Return the currently active whole-number temperature limit in deg C. */
int16_t Temp_GetLimit(void);

/* Evaluate hysteresis-free alarm crossing against current limit:
 *   - Alarm = 1 when temp_c_x10 >  (limit_c * 10)
 *   - Alarm = 0 when temp_c_x10 <= (limit_c * 10)
 * Writes the evaluated state (0 or 1) to *out_alarm_state (if non-NULL).
 * Returns 1 ONLY if the alarm state transitioned (0->1 or 1->0), else 0. */
uint8_t Temp_UpdateAlarm(int16_t temp_c_x10, uint8_t *out_alarm_state);

/* Return the current latched alarm state (0 or 1). */
uint8_t Temp_GetAlarmState(void);

#endif /* TEMP_H */
