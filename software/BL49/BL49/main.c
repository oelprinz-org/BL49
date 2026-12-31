/*
 * BL49.c
 *
 * Created: 22.05.2022 20:35:45
 * Author : Heinrich
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>

#include "config.h"
#include "helpers.h"
#include "adc/adc.h"
#include "dac/dac.h"
#include "cj125/cj125.h"
#include "timer/timer.h"
#include "sensor/sensor.h"
#include "board/board.h"
#include "can/can_network.h"

extern tSensor sensor1;
extern tBoard board;

uint8_t warmupCounter = 0;
uint8_t validCounter = 0;
uint8_t lostCounter = 0;

#if START_BY_CAN
static bool engineRunning = false;
#endif

// activation sources are selected in config.h
static bool sensor_enabled (void)
{
	#if START_BY_IN1
	if (isActive()) return true;
	#endif
	#if START_BY_CAN
	if (engineRunning) return true;
	#endif
	return false;
}

static bool calibrate_sensor (void)
{
	for (uint8_t i = 0; i < 5; i++)
	{
		tcj125_command_status commStatus = cj125_set_calibration_mode();
		timer_delay_ms(100);

		sensor1.Ur_ref_raw = adc_read_UR();
		sensor1.Ur_ref = adc2voltage_millis(sensor1.Ur_ref_raw);
		sensor1.Ua_ref = adc2voltage_millis(adc_read_UA());

		if (commStatus == COMMAND_VALID
		&& is_between(sensor1.Ur_ref_raw, 180, 240)
		&& is_between(sensor1.Ua_ref, 1400, 1600))
		{
			return true;
		}
	}
	return false;
}

int main(void)
{
	uint8_t counter = 0;
	uint16_t adcValue = 0;
	uint16_t pid = 0;
	bool calibrationOk = false;

	// watchdog stays active (approx. 16ms) after a watchdog reset, so disable it first
	MCUSR = 0;
	wdt_disable();

	adc_init();
	dac_init();
	
	board_init(&board);	
	cj125_init();
	sensor_init(&sensor1, 8);
	board_read_inputs(&board);
	
	timer_delay_ms(100);

	sei();
	
	calibrationOk = calibrate_sensor();

	cj125_pump_off();
	timer_delay_ms(100);

	sensor_update_status();
	
	#if USE_CAN
		can_network_init(1);
	#endif
	
	init_1ms_timer();
	wdt_enable(WDTO_250MS);
	
	while(1)
	{
		if (bit_check(TIMER_TASKS, BIT_TIMER_10ms))
		{
			bit_clear(TIMER_TASKS, BIT_TIMER_10ms);
			wdt_reset();
			#if START_BY_CAN
			engineRunning = can_engine_running();
			#endif
			
			if (sensor1.SensorStatus == RUN && sensor1.SystemVoltageOK == true && sensor1.SensorFaultState == OK)
			{
				sensor_update_ua(&sensor1, adc2voltage_millis(adc_read_UA()));
				if (sensor1.LambdaValid) dac_update_output(sensor1.Lambda);
				else dac_set_invalid();
			}
			else
			{
				validCounter = 0;
				sensor1.LambdaValid = false;
				sensor1.Lambda = 0;
				sensor1.O2 = 0;
				sensor1.Ip = 0;
				dac_set_invalid();
			}
			
			#if CAN_PROTOCOL == CAN_PROTOCOL_AEMNET
				can_send_aem_message(sensor1);
			#endif
		}
		
		if (bit_check(TIMER_TASKS, BIT_TIMER_100ms))
		{
			bit_clear(TIMER_TASKS, BIT_TIMER_100ms);
			sensor_update_status();

			if (sensor1.SensorFaultState == FAULT)
			{
				cj125_pump_off();
				heater_setVoltage(0);
				dac_set_invalid();
				led1_setState(OFF);
			}
			
			// is sensor activated? Transition from RESET (inactive) to start up
			if (sensor_enabled() && sensor1.SensorStatus == RESET && !calibrationOk)
			{
				// reference values not plausible: keep heater off
				sensor1.SensorStatus = ERROR;
			}
			else if (sensor_enabled() && sensor1.SensorStatus == RESET && sensor1.SensorFaultState == OK)
			{
				// set sensor to evap_start_up...
				// from now is heater active and starting up
				// first of all, some time (2s are enough) for evaporation (heater = 1,5v)
				sensor1.SensorStatus = EVAP_START_UP;
				heater_setVoltage(1500);
				counter = 0;
				led1_setState(ON);
			} 
			else if (sensor_enabled() && sensor1.SensorStatus == EVAP_START_UP)
			{
				// sensor is in evaporation state, so just check counter 
				counter++;
				
				// if time is over, switch status to next status, WARMING UP
				// set heater to 8.5v
				if (counter == 20)
				{
					warmupCounter = 0;
					sensor1.SensorStatus = WARMING_UP;
					heater_setVoltage(8500);
				}
			}
			
			// transition from non-reset (i.e. warming up, evaporation, run, ...) to dactivated:
			else if (!sensor_enabled() && sensor1.SensorStatus != RESET)
			{
				sensor_shutdown();
				dac_set_invalid();
				led1_setState(OFF);
			}
			
			else if (!sensor_enabled())
			{
				led2_toggle();

			}
		}
		
		if (bit_check(TIMER_TASKS, BIT_TIMER_250ms))
		{
			bit_clear(TIMER_TASKS, BIT_TIMER_250ms);
			
			#if CAN_DEBUG
				can_send_debug_message(sensor1.Ur_ref_raw, adcValue, pid, sensor1.Signature, sensor1.diagRegister);
			#endif
			
			if (sensor_enabled() && sensor1.SensorStatus == WARMING_UP && sensor1.SystemVoltageOK && sensor1.SensorFaultState == OK)
			{
				adcValue = adc_read_UR();
				if (adcValue <= sensor1.Ur_ref_raw + 25)
				{
					// sensor is hot: start controller and pump current
					pid_reset(adcValue);
					lostCounter = 0;
					cj125_pump_on();
					sensor1.SensorStatus = RUN;
				}
				else if (++warmupCounter >= 120)
				{
					// not hot after 30s: something is wrong
					heater_setVoltage(0);
					sensor1.SensorStatus = ERROR;
				}
				else
				{
					if (sensor1.HeaterVoltage < 12000) sensor1.HeaterVoltage += 100;
					heater_setVoltage(sensor1.HeaterVoltage);
				}
				led2_toggle();
			}
			
			// we are in a running state, just adjust PID and heater
			else if (sensor_enabled() && sensor1.SensorStatus == RUN)
			{
				adcValue = adc_read_UR();
				pid = calc_pid(sensor1.Ur_ref_raw, adcValue, true);
				// Bosch: max. 12V effective continuously
				uint16_t dutyMax = voltage2duty_cycle(12000, sensor1.SystemVoltage, 256);
				if (pid > dutyMax) pid = dutyMax;

				heater_setDuty(pid);

				// only for display on CAN
				sensor1.HeaterVoltage = duty_cycle2voltage(sensor1.SystemVoltage, pid, 256);
				sensor1.Ur = adc2voltage_millis(adcValue);
				// Ur close to target for 1s (+/-50 LSB = approx. +/-100 ohms)?
				int16_t diff = (int16_t)adcValue - (int16_t)sensor1.Ur_ref_raw;
				if (diff > -50 && diff < 50)
				{
					lostCounter = 0;
					if (validCounter < 4) validCounter++;
				}
				else
				{
					validCounter = 0;

					// Ur out of range for 10s: temperature unknown, stop heating
					if (++lostCounter >= 40)
					{
						heater_setVoltage(0);
						cj125_pump_off();
						sensor1.SensorFaultState = FAULT;
						sensor1.SensorStatus = ERROR;
					}
				}
				sensor1.LambdaValid = (validCounter >= 4);
			}
		}
		
		if (bit_check(TIMER_TASKS, BIT_TIMER_500ms))
		{
			bit_clear(TIMER_TASKS, BIT_TIMER_500ms);
			if (sensor_enabled() && sensor1.SensorStatus == RUN)
			{
				led2_toggle();
			}
		}
	}
}