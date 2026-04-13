/*
 * can_app.h
 *
 *  Created on: Jan 19, 2026
 *      Author: ishan
 */

#ifndef INC_CAN_APP_H_
#define INC_CAN_APP_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f7xx_hal.h"
#include <stdint.h>

typedef struct
{
  // 0x200: Message_TX_CAN_1
  float dc_current_A;
  float dc_voltage_V;
  float motor_speed_rpm;

  // 0x192: Message_TX_CAN_101
  float throttle_pct;
  float mcu_temp_C;
  float motor_temp_C;
  uint16_t fault_code;

  // 0x126: Message_TX_CAN_102
  float torque_Nm;
  double mode_status;
  double reverse;
  double brake;
  double ready;
  double freewheeling;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double encoder_error;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double throttle_fault;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double controller_under_voltage;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double controller_over_voltage;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double controller_over_temp;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double regeneration;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double motor_undertemperature;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double limp_home;

      /**
       * Range: 0..1 (0..1 -)
       * Scale: 1
       * Offset: 0
       */
      double throttle_not_zeroing;

      double controller_selfcheck_error;

      double motor_overtemperature;
      double motor_stalling;
      double motor_overcurrent;

      double battery_overcurrent;

     double can_bus_err;
      double throttle_voltage;

  // 0x191: Message_TX_CAN_103
  float input_power_W;
  float output_power_W;

  // 0x193: Message_TX_CAN_104
  float odo_km;
  float vehicle_speed_kph;

  // bookkeeping
  uint32_t last_rx_ms;
  uint32_t rx_count;
} motor_telemetry_t;

HAL_StatusTypeDef CAN_APP_Init(CAN_HandleTypeDef *hcan);
motor_telemetry_t CAN_APP_GetTelemetry(void);
uint8_t CAN_APP_IsAlive(uint32_t timeout_ms);
uint8_t CAN_APP_PollOnce(void);
uint32_t CAN_APP_Fifo0Level(void);
HAL_CAN_StateTypeDef CAN_APP_State(void);
uint32_t CAN_APP_LastError(void);

#ifdef __cplusplus
}
#endif


#endif /* INC_CAN_APP_H_ */
