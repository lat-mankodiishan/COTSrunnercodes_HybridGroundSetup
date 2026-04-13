/*
 * DCDC_Querom.h
 *
 *  Created on: Jan 8, 2026
 *      Author: ishan
 */

#ifndef INC_DCDC_QUEROM_H_
#define INC_DCDC_QUEROM_H_

#include "main.h"
#include "stdint.h"
#include "stdbool.h"

// CAN IDs
typedef enum
{
  DCDC_ID_MEAS_1      = 0x0771,
  DCDC_ID_MEAS_2      = 0x0772,
  DCDC_ID_MEAS_3      = 0x0773,
  DCDC_ID_SET_1       = 0x0776,
  DCDC_ID_SET_2       = 0x0777,
  DCDC_ID_STAT_1      = 0x0780,
  DCDC_ID_CONFIG      = 0x0785,
  DCDC_ID_CYCLE       = 0x0786,
  DCDC_ID_ID_MAP      = 0x0787,
  DCDC_ID_RESET_IDMAP = 0x0788,
  DCDC_ID_SLEEP_MODE  = 0x0789,
  DCDC_ID_QUE_IDE     = 0x0791,
  DCDC_ID_EMS_SER     = 0x0792,
  DCDC_ID_FW_VERSION  = 0x0793,
} DCDC_CanId_t;

// CAN Config
typedef enum
{
  DCDC_BAUD_1M     = 0x01,
  DCDC_BAUD_500K   = 0x02,
  DCDC_BAUD_250K   = 0x03,
  DCDC_BAUD_125K   = 0x04,
  DCDC_BAUD_100K   = 0x05,
} DCDC_BaudrateCode_t;

typedef enum
{
  DCDC_FRAME_STD = 0x00,
  DCDC_FRAME_EXT = 0x01,
} DCDC_FrameFormatCode_t;

// Parsed Frames

typedef struct
{
  int16_t temp_abc_C;
  int16_t temp_d_C;
  int16_t temp_amb_C;
  uint8_t dlc_observed;   // device may pad to 8; we accept >=6
} DCDC_Meas1_t;

typedef struct
{
  float   u_lv_abc_V;     // 10 mV/bit
  float   i_lv_abc_A;     // 10 mA/bit (signed)
  float   u_lv_d_V;       // 10 mV/bit
  float   i_lv_d_A;       // 10 mA/bit (unsigned in doc)
  uint8_t dlc_observed;   // should be 8
} DCDC_Meas2_t;

typedef struct
{
  float   u_hv_chg_V;     // 10 mV/bit
  float   u_hv_bus_V;     // 10 mV/bit
  float   i_hv_abc_calc_A;// 10 mA/bit (signed)
  uint8_t dlc_observed;   // should be 6 (but accept >=6)
} DCDC_Meas3_t;

/* STAT_1 is mostly bitfields; we keep both raw bytes + easy flags */
typedef struct
{
  uint8_t b[6];
  uint8_t dlc_observed;

  /* Convenience decoded bits (active high) */
  bool sys_sleepmode;
  bool sys_inrush_ok;
  bool sys_chg;

  bool sys_overtemp;
  bool sys_undertemp;
  bool sys_ovp_cap;
  bool sys_uvp_cap;
  bool sys_ovp_hv;

  bool abc_run;
  bool abc_latchoff;
  bool abc_cycleoff;
  bool abc_pg;
  bool abc_overtemp;

  bool d_run;
  bool d_latchoff;
  bool d_cycleoff;
  bool d_pg;
  bool d_overtemp;
  bool d_uvp_cap;
} DCDC_Stat1_t;

typedef struct
{
  /* Raw setpoints in engineering units as per manual tables */
  uint16_t u_hv_bus_set_mV;     // 10 mV/bit
  int16_t  i_lv_neg_set_mA;     // 10 mA/bit (signed, negative)
  uint16_t u_lv_set_mV;         // 10 mV/bit
  int16_t  i_lv_pos_set_mA;     // 10 mA/bit (signed, positive)
} DCDC_Set1_t;

typedef struct
{
  uint16_t u_chg_hyst_set_mV;   // 10 mV/bit
  uint16_t t_chg_del_set_ms;    // 10 ms/bit (doc says factor 10 ms)
  int16_t  p_chg_set_W;         // 1 W/bit
  int16_t  p_dischg_set_W;      // 1 W/bit (negative range in doc)
} DCDC_Set2_t;

/* System IDs / FW version are 64-bit values per manual */
typedef struct
{
  uint64_t value_le;
  uint8_t  dlc_observed;
} DCDC_U64Frame_t;

typedef struct
{
  /* Temperatures (MEAS_1) */
  int16_t  temp_abc_C;   // main power stage ABC
  int16_t  temp_d_C;     // 24V converter (phase D)
  int16_t  temp_amb_C;   // ambient inside MCU

  /* Port B + 24V output (MEAS_2) */
  float    u_portB_sense_V;   // U_LV_ABC_Meas  (10 mV/bit)
  float    i_portB_A;         // I_LV_ABC_Meas  (10 mA/bit, signed)
  float    u_24V_V;           // U_LV_D_Meas    (10 mV/bit)
  float    i_24V_A;           // I_LV_D_Meas    (10 mA/bit, unsigned)

  /* Port C + Port A + derived Port A current (MEAS_3) */
  float    u_portC_V;         // U_HV_CHG_Meas  (10 mV/bit)
  float    u_portA_V;         // U_HV_BUS_Meas  (10 mV/bit)
  float    i_portA_calc_A;    // I_HV_ABC_Calc  (10 mA/bit, signed)

  /* Bookkeeping */
  uint32_t last_rx_ms_meas1;
  uint32_t last_rx_ms_meas2;
  uint32_t last_rx_ms_meas3;
  uint8_t  dlc_meas1;
  uint8_t  dlc_meas2;
  uint8_t  dlc_meas3;
} DCDC_Monitor_t;

typedef struct {
  float u_portA_set_V;       // 38..50 V
  float u_portB_set_V;       // 6..50 V
  float i_portB_pos_A;       // +15..+100 A
  float i_portB_neg_A;       // -85..-15 A
} DCDC_Set1_Eng_t;

typedef struct {
  float    u_chg_hyst_V;     // 0.90..5.00 V
  uint16_t t_chg_delay_ms;   // 100..5000 ms
  int16_t  p_chg_W;          // 500..5000 W
  int16_t  p_dischg_W;       // -3000..-300 W
} DCDC_Set2_Eng_t;

HAL_StatusTypeDef DCDC_SendSet1_Eng(const DCDC_Set1_Eng_t *s);
HAL_StatusTypeDef DCDC_SendSet2_Eng(const DCDC_Set2_Eng_t *s);

//Driver Init and RX hook

void DCDC_Init(CAN_HandleTypeDef *hcan);

/* Call this from HAL_CAN_RxFifo0MsgPendingCallback AFTER HAL_CAN_GetRxMessage() */
void DCDC_OnRx(const CAN_RxHeaderTypeDef *hdr, const uint8_t data[8]);

HAL_StatusTypeDef DCDC_SendConfig(DCDC_BaudrateCode_t baud, DCDC_FrameFormatCode_t fmt);
HAL_StatusTypeDef DCDC_RequestCycle(uint32_t can_id_to_cycle, uint16_t cycle_time_ms);
HAL_StatusTypeDef DCDC_SendIdMap(uint32_t default_id, uint32_t new_id);
HAL_StatusTypeDef DCDC_SendResetIdMap(void);
HAL_StatusTypeDef DCDC_SendSleepMode(uint16_t sleep_time_seconds);

HAL_StatusTypeDef DCDC_SendSet1(const DCDC_Set1_t *set1);
HAL_StatusTypeDef DCDC_SendSet2(const DCDC_Set2_t *set2);

HAL_StatusTypeDef DCDC_RequestRead_STD(uint16_t std_id, uint8_t dlc);
HAL_StatusTypeDef DCDC_StartTelemetryDefault(float rate_hz);


bool DCDC_GetMeas1(DCDC_Meas1_t *out);
bool DCDC_GetMeas2(DCDC_Meas2_t *out);
bool DCDC_GetMeas3(DCDC_Meas3_t *out);
bool DCDC_GetStat1(DCDC_Stat1_t *out);

bool DCDC_GetQueIde(DCDC_U64Frame_t *out);
bool DCDC_GetEmsSer(DCDC_U64Frame_t *out);
bool DCDC_GetFwVersion(DCDC_U64Frame_t *out);

bool DCDC_GetMonitor(DCDC_Monitor_t *out);
HAL_StatusTypeDef DCDC_FilterAcceptAll(CAN_HandleTypeDef *hcan, uint8_t filter_bank, uint8_t fifo);
HAL_StatusTypeDef DCDC_FilterOnlyStdId(CAN_HandleTypeDef *hcan, uint16_t std_id,
                                       uint8_t filter_bank, uint8_t fifo);


#endif /* INC_DCDC_QUEROM_H_ */
