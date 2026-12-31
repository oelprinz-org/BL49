/*
 * can_network.c
 *
 * Created: 01.06.2022 17:21:56
 *  Author: Heinrich
 */ 

#include "../config.h"
#include "can_network.h"
#include "../helpers.h"
#include "../timer/timer.h"

#define CAN_TX_TIMEOUT_MS	3

#if START_BY_CAN
static uint8_t rpm_data[8];
static st_cmd_t rpm_message;
#endif

	/*
	There are three different types of CAN modules available:
	-> 2.0A - Considers 29 bit ID as an error
	-> 2.0B Passive - Ignores 29 bit ID messages
	-> 2.0B Active - Handles both 11 and 29 bit ID Messages
	*/
	
	/*	
	st_cmd_t message;
	
	message.id.ext = 0x180;
	// message.ctrl.ide = 0;			// standard CAN frame type (2.0A)
	
	message.ctrl.ide = 1;				// we are using extended ID, check can_lib.c:118
	message.ctrl.rtr = 0;				// this message object is not requesting a remote node to transmit data back
	message.dlc = 1;
	message.cmd = CMD_TX_DATA;
	// message.pt_data = 0x01;
	
	while(can_cmd(&message) != CAN_CMD_ACCEPTED);					// wait for MOb to configure
	while(can_get_status(&message) == CAN_STATUS_NOT_COMPLETED);	// wait for a transmit request to come in, and send a response
	*/

#if START_BY_CAN
// set up one MOb to receive the engine speed message
static void rpm_receive_start (void)
{
	#if RPM_CAN_EXT
		rpm_message.id.ext = RPM_CAN_ID;
	#else
		rpm_message.id.std = RPM_CAN_ID;
	#endif
	rpm_message.ctrl.ide = RPM_CAN_EXT;
	rpm_message.dlc = 8;
	rpm_message.pt_data = rpm_data;
	rpm_message.cmd = CMD_RX_DATA_MASKED;
	can_cmd(&rpm_message);
}
#endif

void can_network_init (uint8_t mode)
{
	can_init(mode);
	
	#if START_BY_CAN
	rpm_receive_start();
	#endif
}

#if START_BY_CAN
// call every 10ms
bool can_engine_running (void)
{
	static bool running = false;
	static uint16_t rpm = 0;
	static uint16_t timer = 0;
	static uint8_t age = 0;

	uint8_t status = can_get_status(&rpm_message);

	// no engine speed received for 1s: treat as engine off
	if (age < RPM_TIMEOUT) age++;
	else rpm = 0;

	if (status == CAN_STATUS_COMPLETED && rpm_message.dlc >= RPM_CAN_MIN_DLC)
	{
		rpm = (uint16_t)((uint32_t) RPM_RAW(rpm_data) * RPM_MUL / RPM_DIV);
		age = 0;
	}

	// message received or error: re-arm the MOb
	if (status != CAN_STATUS_NOT_COMPLETED) rpm_receive_start();

	bool change = running ? (rpm < RPM_OFF) : (rpm >= RPM_ON);
	timer = change ? timer + 1 : 0;

	if (timer >= (running ? RPM_OFF_TIME : RPM_ON_TIME))
	{
		running = !running;
		timer = 0;
	}
	return running;
}
#endif

#if USE_CAN_TX
static void can_send (st_cmd_t *message)
{
	uint8_t start = (uint8_t) ms_counter;

	// no free MOb: drop, message
	if (can_cmd(message) != CAN_CMD_ACCEPTED) return;

	while (can_get_status(message) == CAN_STATUS_NOT_COMPLETED)
	{
		if ((uint8_t)((uint8_t) ms_counter - start) >= CAN_TX_TIMEOUT_MS)
		{
			// cancel sending, free MOb
			message->cmd = CMD_ABORT;
			can_cmd(message);
			return;
		}
	}
}
#endif

#if CAN_PROTOCOL == CAN_PROTOCOL_AEMNET
void can_send_aem_message(tSensor sensor)
{
	st_cmd_t aem_message;
	uint16_t tmpLambda;
	
	T_BYTE6_AEM byte6;
	T_BYTE7_AEM byte7;	
	
	aem_message.id.ext = CAN_AEMNET_ID;
	aem_message.ctrl.ide = 1;
	aem_message.ctrl.rtr = 0;
	aem_message.dlc = 8;
	aem_message.cmd = CMD_TX_DATA;
	uint8_t aem_pt_data[aem_message.dlc];
	
	tmpLambda = sensor.Lambda*10;
	aem_pt_data[0] = high(tmpLambda);
	aem_pt_data[1] = low(tmpLambda);

	aem_pt_data[2] = high(sensor.O2);
	aem_pt_data[3] = low(sensor.O2);

	aem_pt_data[4] = (sensor.SystemVoltage / 100);
	aem_pt_data[5] = (sensor.HeaterVoltage / 100);
	
	byte6.raw_byte = 0;	// set whole byte to zero
	byte6.signals.SensorDetectedStatus = sensor.SensorDetectedStatus;
	byte6.signals.DataValidState = sensor.LambdaValid ? 1 : 0;
	byte6.signals.UsingFreeAirCal = 0x0;
	aem_pt_data[6] = byte6.raw_byte;
	
	byte7.raw_byte = 0; // set whole byte to zero
	byte7.signals.SensorFaultState = (sensor.SensorFaultState == FAULT || sensor.SensorStatus == ERROR) ? 1 : 0;
	byte7.signals.SensorStatus = sensor.SensorStatus;
	aem_pt_data[7] = byte7.raw_byte;
	
	aem_message.pt_data = &aem_pt_data[0];
	
	can_send(&aem_message);
}
#endif

#if CAN_DEBUG
void can_send_debug_message(uint16_t ur_ref_raw, uint16_t ur_raw, uint8_t pid, uint8_t signature, uint8_t diagRegister)
{
	st_cmd_t debug_message;
	debug_message.id.ext = CAN_DEBUG_ID;
	debug_message.ctrl.ide = 1;
	debug_message.ctrl.rtr = 0;
	debug_message.dlc = 7;
	debug_message.cmd = CMD_TX_DATA;
	uint8_t pt_data[debug_message.dlc];
	
	pt_data[0] = low(ur_ref_raw);
	pt_data[1] = high(ur_ref_raw);
	pt_data[2] = low(ur_raw);
	pt_data[3] = high(ur_raw);
	pt_data[4] = pid;
	pt_data[5] = signature;
	pt_data[6] = diagRegister;
	
	debug_message.pt_data = &pt_data[0];
	
	can_send(&debug_message);
}
#endif