/*
 * dac.c
 *
 * Created: 22.05.2022 22:20:03
 *  Author: Heinrich
 */ 

#include "dac.h"

/*
Lambda 0.65 --> 0.25
Lambda 1.30 --> 4.8

voltage = 7*lambda - 4.3
or
voltage_millis = 7 * lambda (with factor 1000, 650 for 0.65) - 4300
*/

// lambda factor: 1000
// voltage factor: 1000

#if ANALOG_OUTPUT == ANALOG_NARROWBAND
// lambda factor: 1000, voltage in mV
static const uint16_t nb_lambda[] =     {900, 950, 980, 990, 995, 1000, 1005, 1010, 1020, 1050, 1100};
static const uint16_t nb_millivolts[] = {850, 820, 780, 740, 650,  450,  250,  150,  100,   70,   50};
#define NB_POINTS	(sizeof(nb_lambda) / sizeof(nb_lambda[0]))
#endif

#if ANALOG_OUTPUT == ANALOG_LINEAR
uint16_t lambda_values_milli[] = {650, 700, 750, 800, 850, 900, 950, 1000, 1050, 1100, 1150, 1200, 1250, 1300};
uint16_t voltage_values_milli[] = {250, 600, 950, 1300, 1650, 2000, 2350, 2700, 3050, 3400, 3750, 4100, 4450, 4800};
uint16_t dac_values[] = {51, 123, 195, 266, 338, 410, 481, 553, 625, 696, 768, 840, 911, 983};

static uint16_t calculate_dac_value (uint16_t lambda_millis)
{
	uint16_t retVal = 0;
	uint8_t counter = 0;
	uint16_t voltage_millis = 0;
	
	// check agains ends:
	if (lambda_millis <= lambda_values_milli[0])
	{
		retVal = dac_values[0];
	}
	
	if ( lambda_millis >= lambda_values_milli[13])
	{
		retVal = dac_values[13];
	}
	
	
	while (retVal == 0 && counter < 14)
	{
		// do we have exact value?
		if (lambda_values_milli[counter] == lambda_millis)
		{
			retVal = dac_values[counter];
		}
		
		// are we between two values? if so, calculate
		else if (lambda_values_milli[counter] <= lambda_millis && lambda_millis <= lambda_values_milli[counter + 1])
		{
			// calculate voltage for given lambda:
			voltage_millis = lambda_millis * 7 - 4300;
			retVal = voltage2dac_millis(voltage_millis);	
		}
		counter++;
	}
	
	return retVal;	
}
#endif

#if ANALOG_OUTPUT == ANALOG_NARROWBAND
static uint16_t calculate_dac_value (uint16_t lambda_millis)
{
	uint16_t millivolts = nb_millivolts[NB_POINTS - 1];

	if (lambda_millis <= nb_lambda[0])
	{
		millivolts = nb_millivolts[0];
	}
	else
	{
		for (uint8_t i = 1; i < NB_POINTS; i++)
		{
			if (lambda_millis <= nb_lambda[i])
			{
				// linear interpolation, voltage falls with rising lambda
				uint16_t dx = nb_lambda[i] - nb_lambda[i - 1];
				uint16_t dy = nb_millivolts[i - 1] - nb_millivolts[i];
				millivolts = nb_millivolts[i - 1] - (uint16_t)((uint32_t) dy * (lambda_millis - nb_lambda[i - 1]) / dx);
				break;
			}
		}
	}
	return voltage2dac_millis(millivolts);
}
#endif

void dac_init (void)
{
	#if ANALOG_OUTPUT != ANALOG_NONE
	// dac output enable, dac enable, no autotrigger
	DACON = (1 << DAOE) |(1 << DAEN);
	#endif
	dac_set_invalid();
}

// lambda is not valid: output a defined voltage, see config.h
void dac_set_invalid (void)
{
	#if ANALOG_OUTPUT != ANALOG_NONE
	DAC = voltage2dac_millis(ANALOG_INVALID_MV);
	#endif
}

void dac_update_output (uint16_t lambda_millis)
{
	#if ANALOG_OUTPUT != ANALOG_NONE
	DAC = calculate_dac_value(lambda_millis);
	#else
	(void) lambda_millis;
	#endif
}