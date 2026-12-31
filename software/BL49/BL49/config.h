/*
 * config.h
 *
 * Created: 23.05.2022 16:38:48
 *  Author: Heinrich
 */ 


#ifndef CONFIG_H_
#define CONFIG_H_

#ifndef F_CPU
#warning "F_CPU was not defined yet, is now defined with 16MHz"
#define F_CPU 16000000     /* crystal with 16 Mhz */
#endif

#ifndef FOSC
#warning "FOSC was not defined yet, is now defined with F_CPU/1000"
#define FOSC	F_CPU/1000
#endif

#ifndef CAN_BAUDRATE
#warning "CAN_BAUDRATE was not defined yet, is now defined with 500kbit"
#define CAN_BAUDRATE	500
#endif

// ---- activation: at least one source ----
#define START_BY_IN1		1		// IN1 to ground
#define START_BY_CAN		1		// engine speed on CAN

// ---- engine speed message, only used with START_BY_CAN ----
#define RPM_CAN_ID			0x316	// E46 DME1
#define RPM_CAN_EXT			0		// 0 = 11 bit ID, 1 = 29 bit ID
#define RPM_CAN_MIN_DLC		4		// bytes needed for the value below
#define RPM_RAW(d)			make_u16t((d)[3], (d)[2])	// high byte, low byte
#define RPM_MUL				10		// rpm = raw * 10 / 64
#define RPM_DIV				64

#define RPM_ON				500		// rpm
#define RPM_OFF				300		// rpm
#define RPM_ON_TIME			200		// 200 x 10ms = 2s
#define RPM_OFF_TIME		300		// 300 x 10ms = 3s
#define RPM_TIMEOUT			100		// 100 x 10ms = 1s

// ---- CAN output ----
#define CAN_PROTOCOL_NONE		0
#define CAN_PROTOCOL_AEMNET		1

#define CAN_PROTOCOL			CAN_PROTOCOL_AEMNET
#define CAN_AEMNET_ID			0x180	// 29 bit ID, 0x180..0x18F

#define CAN_DEBUG				1		// debug message every 250ms
#define CAN_DEBUG_ID			0x200	// 29 bit ID

// ---- analog output (OUT1) ----
#define ANALOG_NONE				0
#define ANALOG_LINEAR			1		// 0.25V = lambda 0.65, 4.8V = lambda 1.30
#define ANALOG_NARROWBAND		2		// emulates a narrowband sensor, 0.05V..0.85V

#define ANALOG_OUTPUT			ANALOG_LINEAR

// ---- derived values and checks, do not edit ----
#define USE_CAN_TX		(CAN_PROTOCOL != CAN_PROTOCOL_NONE || CAN_DEBUG)
#define USE_CAN			(START_BY_CAN || USE_CAN_TX)

#if ANALOG_OUTPUT == ANALOG_NARROWBAND
#define ANALOG_INVALID_MV	450		// like a cold sensor, 0V would mean lean
#else
#define ANALOG_INVALID_MV	0
#endif

#if ANALOG_OUTPUT != ANALOG_NONE && ANALOG_OUTPUT != ANALOG_LINEAR && ANALOG_OUTPUT != ANALOG_NARROWBAND
#error "config.h: unknown ANALOG_OUTPUT"
#endif

#if CAN_PROTOCOL != CAN_PROTOCOL_NONE && CAN_PROTOCOL != CAN_PROTOCOL_AEMNET
#error "config.h: unknown CAN_PROTOCOL"
#endif

#if CAN_PROTOCOL == CAN_PROTOCOL_AEMNET && (CAN_AEMNET_ID < 0x180 || CAN_AEMNET_ID > 0x18F)
#error "config.h: CAN_AEMNET_ID must be 0x180..0x18F"
#endif

#if !START_BY_IN1 && !START_BY_CAN
#error "config.h: no activation source selected"
#endif

#endif /* CONFIG_H_ */