/*
 * can_app.c
 *
 *  Created on: Jan 19, 2026
 *      Author: ishan
 */

//
//#include "can_app.h"
//#include "dbc_v00.h"
//#include <string.h>
//
//static CAN_HandleTypeDef *s_hcan = NULL;
//static volatile motor_telemetry_t s_tel;
//volatile uint32_t g_last_id = 0;
//volatile uint8_t  g_last_ide = 0;
//volatile uint8_t  g_last_dlc = 0;
//volatile uint8_t  g_last_data[8] = {0};
//volatile uint32_t g_rx_std = 0;
//volatile uint32_t g_rx_ext = 0;
//
//static HAL_StatusTypeDef CAN_APP_FilterAcceptAllFifo0(CAN_HandleTypeDef *hcan)
//{
//  CAN_FilterTypeDef f = {0};
//
//  f.FilterBank = 0;
//  f.FilterMode = CAN_FILTERMODE_IDMASK;
//  f.FilterScale = CAN_FILTERSCALE_32BIT;
//  f.FilterFIFOAssignment = CAN_FILTER_FIFO0;
//  f.FilterActivation = ENABLE;
//
//  // Accept all IDs (STD+EXT)
//  f.FilterIdHigh = 0x0000;
//  f.FilterIdLow  = 0x0000;
//  f.FilterMaskIdHigh = 0x0000;
//  f.FilterMaskIdLow  = 0x0000;
//
//  f.SlaveStartFilterBank = 14;
//
//  return HAL_CAN_ConfigFilter(hcan, &f);
//}
//
//HAL_StatusTypeDef CAN_APP_Init(CAN_HandleTypeDef *hcan)
//{
//  HAL_StatusTypeDef st_filter, st_start, st_notif;
//
//  s_hcan = hcan;
//
//  st_filter = CAN_APP_FilterAcceptAllFifo0(hcan);
//
//  st_start = HAL_CAN_Start(hcan);
//
//  st_notif = HAL_CAN_ActivateNotification(hcan, CAN_IT_RX_FIFO0_MSG_PENDING);
//
//  // Put breakpoint here and WATCH the variables (no function calls in watch)
//  if (st_filter != HAL_OK) return HAL_ERROR;
//  if (st_start  != HAL_OK) return HAL_ERROR;
//  if (st_notif  != HAL_OK) return HAL_ERROR;
////  CAN_TxHeaderTypeDef txh = {0};
////  uint32_t mbx;
////  uint8_t d[8] = {1,2,3,4,5,6,7,8};
////
////  txh.StdId = 0x200;
////  txh.IDE = CAN_ID_STD;
////  txh.RTR = CAN_RTR_DATA;
////  txh.DLC = 8;
////
////  if (HAL_CAN_AddTxMessage(hcan, &txh, d, &mbx) != HAL_OK)
////  {
////    printf("TX failed err=0x%08lx\r\n", (unsigned long)HAL_CAN_GetError(hcan));
////  }
////
////  HAL_Delay(10); // give it a moment
////  printf("fifo0=%lu rx=%lu\r\n",
////         (unsigned long)HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO0),
////         (unsigned long)CAN_APP_GetTelemetry().rx_count);
//
//
//  return HAL_OK;
//}
//
//motor_telemetry_t CAN_APP_GetTelemetry(void)
//{
//  motor_telemetry_t copy;
//  memcpy(&copy, (const void*)&s_tel, sizeof(copy));
//  return copy;
//}
//
//uint8_t CAN_APP_IsAlive(uint32_t timeout_ms)
//{
//  uint32_t now = HAL_GetTick();
//  return ((now - s_tel.last_rx_ms) <= timeout_ms) ? 1u : 0u;
//}
//
//static void CAN_APP_HandleStd(uint16_t id, const uint8_t d[8])
//{
//  s_tel.last_rx_ms = HAL_GetTick();
//  s_tel.rx_count++;
//
//  switch (id)
//  {
//    case DBC_V00_MESSAGE_TX_CAN_1_FRAME_ID:
//    {
//      struct dbc_v00_message_tx_can_1_t m;
//      if (dbc_v00_message_tx_can_1_unpack(&m, d, 8) == 0)
//      {
//        s_tel.dc_current_A    = (float)dbc_v00_message_tx_can_1_dc_current_decode(m.dc_current);
//        s_tel.dc_voltage_V    = (float)dbc_v00_message_tx_can_1_dc_voltage_decode(m.dc_voltage);
//        s_tel.motor_speed_rpm = (float)dbc_v00_message_tx_can_1_motor_speed_decode(m.motor_speed);
//      }
//    } break;
//
//    case DBC_V00_MESSAGE_TX_CAN_101_FRAME_ID:
//    {
//      struct dbc_v00_message_tx_can_101_t m;
//      if (dbc_v00_message_tx_can_101_unpack(&m, d, 8) == 0)
//      {
//        s_tel.throttle_pct = (float)dbc_v00_message_tx_can_101_throttle_percentage_decode(m.throttle_percentage);
//        s_tel.mcu_temp_C   = (float)dbc_v00_message_tx_can_101_mcu_tem_decode(m.mcu_tem);
//        s_tel.motor_temp_C = (float)dbc_v00_message_tx_can_101_motor_tem_decode(m.motor_tem);
//        s_tel.fault_code   = (uint16_t)m.fault_code;
//      }
//    } break;
//
//    case DBC_V00_MESSAGE_TX_CAN_102_FRAME_ID:
//    {
//      struct dbc_v00_message_tx_can_102_t m;
//      if (dbc_v00_message_tx_can_102_unpack(&m, d, 8) == 0)
//      {
//        s_tel.torque_Nm   = (float)dbc_v00_message_tx_can_102_torque_value_decode(m.torque_value);
//        s_tel.mode_status = (uint8_t)m.mode_status;
//        s_tel.reverse     = (uint8_t)m.reverse;
//        s_tel.brake       = (uint8_t)m.brake;
//        s_tel.ready       = (uint8_t)m.ready;
//      }
//    } break;
//
//    case DBC_V00_MESSAGE_TX_CAN_103_FRAME_ID:
//    {
//      struct dbc_v00_message_tx_can_103_t m;
//      if (dbc_v00_message_tx_can_103_unpack(&m, d, 8) == 0)
//      {
//        s_tel.input_power_W  = (float)dbc_v00_message_tx_can_103_input_power_decode(m.input_power);
//        s_tel.output_power_W = (float)dbc_v00_message_tx_can_103_output_power_decode(m.output_power);
//      }
//    } break;
//
//    case DBC_V00_MESSAGE_TX_CAN_104_FRAME_ID:
//    {
//      struct dbc_v00_message_tx_can_104_t m;
//      if (dbc_v00_message_tx_can_104_unpack(&m, d, 8) == 0)
//      {
//        s_tel.odo_km            = (float)dbc_v00_message_tx_can_104_odo_reading_decode(m.odo_reading);
//        s_tel.vehicle_speed_kph = (float)dbc_v00_message_tx_can_104_vehicle_speed_decode(m.vehicle_speed);
//      }
//    } break;
//
//    default:
//      break;
//  }
//}
////
////void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
////{
////  if (s_hcan == NULL) return;
////  if (hcan != s_hcan) return;
////
////  CAN_RxHeaderTypeDef rh;
////  uint8_t d[8];
////
////  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rh, d) != HAL_OK) return;
////
////  //if (rh.IDE != CAN_ID_STD) return;
////  if (rh.RTR != CAN_RTR_DATA) return;
////  if (rh.DLC != 8) return;
////
////  CAN_APP_HandleStd((uint16_t)rh.StdId, d);
////}
//void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
//{
//  if (s_hcan == NULL) return;
//  if (hcan != s_hcan) return;
//
//  CAN_RxHeaderTypeDef rh;
//  uint8_t d[8];
//
//  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rh, d) != HAL_OK) return;
//
//  // Count and capture last frame (for debug)
//  g_last_ide = (uint8_t)rh.IDE;
//  g_last_dlc = (uint8_t)rh.DLC;
//  if (rh.IDE == CAN_ID_STD) { g_last_id = rh.StdId; g_rx_std++; }
//  else                     { g_last_id = rh.ExtId; g_rx_ext++; }
//  memcpy((void*)g_last_data, d, 8);
//
//  // Only decode your DBC telemetry (which is STD IDs)
//  if (rh.IDE == CAN_ID_STD && rh.RTR == CAN_RTR_DATA && rh.DLC == 8)
//  {
//    CAN_APP_HandleStd((uint16_t)rh.StdId, d);
//  }
//}
//
//uint8_t CAN_APP_PollOnce(void)
//{
//  if (s_hcan == NULL) return 0;
//  uint32_t x = HAL_CAN_GetRxFifoFillLevel(s_hcan, CAN_RX_FIFO0);
//  if (x== 0)
//    return 0;
//
//  CAN_RxHeaderTypeDef rh;
//  uint8_t d[8];
//
//  if (HAL_CAN_GetRxMessage(s_hcan, CAN_RX_FIFO0, &rh, d) != HAL_OK)
//    return 0;
//
//  if (rh.IDE == CAN_ID_STD && rh.RTR == CAN_RTR_DATA && rh.DLC == 8)
//    CAN_APP_HandleStd((uint16_t)rh.StdId, d);
//
//  return 1;
//}
//
//uint32_t CAN_APP_Fifo0Level(void)
//{
//  if (s_hcan == NULL) return 0;
//  return HAL_CAN_GetRxFifoFillLevel(s_hcan, CAN_RX_FIFO0);
//}
//
//HAL_CAN_StateTypeDef CAN_APP_State(void)
//{
//  if (s_hcan == NULL) return HAL_CAN_STATE_RESET;
//  return HAL_CAN_GetState(s_hcan);
//}
//
//uint32_t CAN_APP_LastError(void)
//{
//  if (s_hcan == NULL) return 0;
//  return HAL_CAN_GetError(s_hcan);
//}

























/*
 * can_parser.c
 *
 *  Created on: Feb 3, 2026
 *      Author: Amit
 */

#include "can_app.h"
#include "dbc_v00.h"

#include "UART_data.h"

#include "stm32f7xx_hal.h"
#include <string.h>

/* ============================================================
 * STATIC MODULE STATE
 * ============================================================ */

/* HAL CAN handle provided by CubeMX */
static CAN_HandleTypeDef *s_hcan = NULL;

/* Latest decoded telemetry (written in ISR, read by application) */
static volatile motor_telemetry_t s_tel = {0};

extern HybridPowertrain_t powertrain_data;

/* ============================================================
 * DEBUG / DIAGNOSTIC GLOBALS (USED BY main.c)
 * ============================================================ */

volatile uint32_t g_rx_std  = 0;
volatile uint32_t g_rx_ext  = 0;
volatile uint32_t g_last_id = 0;
volatile uint8_t  g_last_ide = 0;
volatile uint8_t  g_last_dlc = 0;
volatile uint8_t  g_last_data[8] = {0};

/* ============================================================
 * INTERNAL HELPERS
 * ============================================================ */

/**
 * @brief Configure CAN filter to accept ALL frames into FIFO0
 *
 * Why:
 *  - Simplest, safest starting point
 *  - Filtering is done later in software
 */
static HAL_StatusTypeDef CAN_APP_FilterAcceptAllFifo0(CAN_HandleTypeDef *hcan)
{
    CAN_FilterTypeDef f = {0};

    f.FilterBank = 0;
    f.FilterMode = CAN_FILTERMODE_IDMASK;
    f.FilterScale = CAN_FILTERSCALE_32BIT;
    f.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    f.FilterActivation = ENABLE;

    /* Accept all STD + EXT IDs */
    f.FilterIdHigh = 0x0000;
    f.FilterIdLow  = 0x0000;
    f.FilterMaskIdHigh = 0x0000;
    f.FilterMaskIdLow  = 0x0000;

    /* Required when dual CAN present (safe even if single CAN) */
    f.SlaveStartFilterBank = 14;

    return HAL_CAN_ConfigFilter(hcan, &f);
}

/**
 * @brief Decode one STANDARD-ID CAN frame using DBC
 *
 * This function:
 *  - Is called ONLY for valid STD, DATA, DLC=8 frames
 *  - Updates telemetry atomically
 */
static void CAN_APP_HandleStd(uint16_t std_id, const uint8_t data[8])
{
    s_tel.last_rx_ms = HAL_GetTick();
    s_tel.rx_count++;

    switch (std_id)
    {
        case DBC_V00_MESSAGE_TX_CAN_1_FRAME_ID:
        {
            struct dbc_v00_message_tx_can_1_t m;
            if (dbc_v00_message_tx_can_1_unpack(&m, data, 8) == 0)
            {
                s_tel.dc_current_A =
                    (float)dbc_v00_message_tx_can_1_dc_current_decode(m.dc_current);

                s_tel.dc_voltage_V =
                    (float)dbc_v00_message_tx_can_1_dc_voltage_decode(m.dc_voltage);

                s_tel.motor_speed_rpm =
                    (float)dbc_v00_message_tx_can_1_motor_speed_decode(m.motor_speed);
            }
        } break;

        case DBC_V00_MESSAGE_TX_CAN_101_FRAME_ID:
        {
            struct dbc_v00_message_tx_can_101_t m;
            if (dbc_v00_message_tx_can_101_unpack(&m, data, 8) == 0)
            {
                s_tel.throttle_pct =
                    (float)dbc_v00_message_tx_can_101_throttle_percentage_decode(m.throttle_percentage);

                s_tel.mcu_temp_C =
                    (float)dbc_v00_message_tx_can_101_mcu_tem_decode(m.mcu_tem);

                s_tel.motor_temp_C =
                    (float)dbc_v00_message_tx_can_101_motor_tem_decode(m.motor_tem);

                s_tel.fault_code = (uint16_t)m.fault_code;
            }
        } break;

        case DBC_V00_MESSAGE_TX_CAN_102_FRAME_ID:
        {
            struct dbc_v00_message_tx_can_102_t m;
            if (dbc_v00_message_tx_can_102_unpack(&m, data, 8) == 0)
            {
                s_tel.torque_Nm =
                    (float)dbc_v00_message_tx_can_102_torque_value_decode(m.torque_value);

                s_tel.mode_status = (double)m.mode_status;
                s_tel.reverse     = (double)m.reverse;
                s_tel.brake       = (double)m.brake;
                s_tel.ready       = (double)m.ready;
                s_tel.freewheeling = (double)m.freewheeling;
                s_tel.encoder_error = (double) m.encoder_error;
                s_tel.throttle_fault = (double) m.throttle_fault;
                s_tel.controller_under_voltage=    (double) m.controller_under_voltage;
                s_tel.controller_over_voltage=(double) m.controller_over_voltage;
                s_tel.controller_over_temp = (double) m.controller_over_temp;
                s_tel.regeneration =    (double) m.regeneration;
                s_tel.motor_undertemperature = (double) m.motor_undertemperature;
                s_tel.limp_home  =  (double)m.limp_home;
                s_tel.throttle_not_zeroing=(double) m.throttle_not_zeroing;
                s_tel.controller_selfcheck_error= (double) m.controller_selfcheck_error;
                s_tel.motor_overtemperature = (double) m.motor_overtemperature;
                s_tel.motor_stalling = (double) m.motor_stalling;
                s_tel.motor_overcurrent=(double) m.motor_overcurrent;
                s_tel.battery_overcurrent =(double) m.battery_overcurrent;
                s_tel.can_bus_err = (double) m.can_bus_err;
                s_tel.throttle_voltage =    (double) dbc_v00_message_tx_can_102_throttle_voltage_decode (m.throttle_voltage);

            }
        } break;

        case DBC_V00_MESSAGE_TX_CAN_103_FRAME_ID:
        {
            struct dbc_v00_message_tx_can_103_t m;
            if (dbc_v00_message_tx_can_103_unpack(&m, data, 8) == 0)
            {
                s_tel.input_power_W =
                    (float)dbc_v00_message_tx_can_103_input_power_decode(m.input_power);

                s_tel.output_power_W =
                    (float)dbc_v00_message_tx_can_103_output_power_decode(m.output_power);
            }
        } break;

        case DBC_V00_MESSAGE_TX_CAN_104_FRAME_ID:
        {
            struct dbc_v00_message_tx_can_104_t m;
            if (dbc_v00_message_tx_can_104_unpack(&m, data, 8) == 0)
            {
                s_tel.odo_km =
                    (float)dbc_v00_message_tx_can_104_odo_reading_decode(m.odo_reading);

                s_tel.vehicle_speed_kph =
                    (float)dbc_v00_message_tx_can_104_vehicle_speed_decode(m.vehicle_speed);
            }
        } break;

        default:
            /* Unknown STD ID → safely ignored */
            break;
    }
}

/* ============================================================
 * PUBLIC API
 * ============================================================ */

HAL_StatusTypeDef CAN_APP_Init(CAN_HandleTypeDef *hcan)
{
    if (hcan == NULL)
        return HAL_ERROR;

    s_hcan = hcan;

    if (CAN_APP_FilterAcceptAllFifo0(hcan) != HAL_OK)
        return HAL_ERROR;

    if (HAL_CAN_Start(hcan) != HAL_OK)
        return HAL_ERROR;

    if (HAL_CAN_ActivateNotification(hcan,
            CAN_IT_RX_FIFO0_MSG_PENDING |
            CAN_IT_BUSOFF |
            CAN_IT_ERROR) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}

motor_telemetry_t CAN_APP_GetTelemetry(void)
{
    motor_telemetry_t copy;
    memcpy(&copy, (const void *)&s_tel, sizeof(copy));
    return copy;
}

uint8_t CAN_APP_IsAlive(uint32_t timeout_ms)
{
    uint32_t now = HAL_GetTick();
    return ((now - s_tel.last_rx_ms) <= timeout_ms) ? 1u : 0u;
}

/* ============================================================
 * RX INTERRUPT CALLBACK
 * ============================================================ */

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan != s_hcan)
        return;

    CAN_RxHeaderTypeDef hdr;
    uint8_t data[8];

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &hdr, data) != HAL_OK)
        return;

    /* Capture raw frame for debugger */
    g_last_ide = (uint8_t)hdr.IDE;
    g_last_dlc = (uint8_t)hdr.DLC;

    if (hdr.IDE == CAN_ID_STD)
    {
        g_last_id = hdr.StdId;
        g_rx_std++;
    }
    else
    {
        g_last_id = hdr.ExtId;
        g_rx_ext++;
    }

    memcpy((void *)g_last_data, data, 8);

    /* Decode ONLY valid telemetry frames */
//    if (hdr.IDE == CAN_ID_STD &&
//        hdr.RTR == CAN_RTR_DATA &&
//        hdr.DLC == 8)
//    {
        CAN_APP_HandleStd((uint16_t)hdr.StdId, data);

        powertrain_data.DC_bus_V = s_tel.dc_voltage_V;
        powertrain_data.DC_bus_C = s_tel.dc_current_A;
        powertrain_data.rpm = s_tel.motor_speed_rpm;
        powertrain_data.throttle = s_tel.throttle_voltage;

//    }
}

/* ============================================================
 * OPTIONAL POLLING SUPPORT (DEBUG / NON-INTERRUPT MODE)
 * ============================================================ */

uint8_t CAN_APP_PollOnce(void)
{
    if (s_hcan == NULL)
        return 0;

    if (HAL_CAN_GetRxFifoFillLevel(s_hcan, CAN_RX_FIFO0) == 0)
        return 0;

    CAN_RxHeaderTypeDef hdr;
    uint8_t data[8];

    if (HAL_CAN_GetRxMessage(s_hcan, CAN_RX_FIFO0, &hdr, data) != HAL_OK)
        return 0;

    if (hdr.IDE == CAN_ID_STD &&
        hdr.RTR == CAN_RTR_DATA &&
        hdr.DLC == 8)
    {
        CAN_APP_HandleStd((uint16_t)hdr.StdId, data);
    }

    return 1;
}

uint32_t CAN_APP_Fifo0Level(void)
{
    if (s_hcan == NULL)
        return 0;

    return HAL_CAN_GetRxFifoFillLevel(s_hcan, CAN_RX_FIFO0);
}

HAL_CAN_StateTypeDef CAN_APP_State(void)
{
    if (s_hcan == NULL)
        return HAL_CAN_STATE_RESET;

    return HAL_CAN_GetState(s_hcan);
}

uint32_t CAN_APP_LastError(void)
{
    if (s_hcan == NULL)
        return 0;

    return HAL_CAN_GetError(s_hcan);
}
