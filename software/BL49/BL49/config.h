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

#if !START_BY_IN1 && !START_BY_CAN
#error "config.h: no activation source selected"
#endif

#endif /* CONFIG_H_ */