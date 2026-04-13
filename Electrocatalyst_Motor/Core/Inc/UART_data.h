/*
 * UART_data.h
 *
 *  Created on: Feb 7, 2026
 *      Author: Pushk
 */

#ifndef INC_UART_DATA_H_
#define INC_UART_DATA_H_

#include <stdint.h>

typedef struct{
	uint32_t time_period;
	float DC_bus_V;
	float DC_bus_C;
	float Phase[3];
	float throttle;
	uint32_t rpm;
}HybridPowertrain_t;


#endif /* INC_UART_DATA_H_ */
