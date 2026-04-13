#include "DCDC_Querom.h"
#include <string.h>

/* Validation codes from manual:
 * RESET_ID_MAP code = 0x148A, SLEEP_MODE code = 0xFEDC
 */
#define DCDC_RESET_IDMAP_CODE   0x148A
#define DCDC_SLEEP_MODE_CODE    0xFEDC

static CAN_HandleTypeDef *s_hcan = NULL;

/* Latest decoded frames */
static volatile bool s_has_meas1 = false;
static volatile bool s_has_meas2 = false;
static volatile bool s_has_meas3 = false;
static volatile bool s_has_stat1 = false;
static volatile bool s_has_que_ide = false;
static volatile bool s_has_ems_ser = false;
static volatile bool s_has_fw_ver  = false;

static DCDC_Meas1_t     s_meas1;
static DCDC_Meas2_t     s_meas2;
static DCDC_Meas3_t     s_meas3;
static DCDC_Stat1_t     s_stat1;
static DCDC_U64Frame_t  s_que_ide;
static DCDC_U64Frame_t  s_ems_ser;
static DCDC_U64Frame_t  s_fw_ver;

static volatile uint32_t s_last_ms_meas1 = 0;
static volatile uint32_t s_last_ms_meas2 = 0;
static volatile uint32_t s_last_ms_meas3 = 0;

static inline void put_u16_le(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static inline void put_i16_le(uint8_t *p, int16_t v)  { put_u16_le(p, (uint16_t)v); }
static inline void put_u32_le(uint8_t *p, uint32_t v)
{
  p[0] = (uint8_t)(v);
  p[1] = (uint8_t)(v >> 8);
  p[2] = (uint8_t)(v >> 16);
  p[3] = (uint8_t)(v >> 24);
}

static inline uint16_t get_u16_le(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static inline int16_t  get_i16_le(const uint8_t *p) { return (int16_t)get_u16_le(p); }
static inline uint32_t get_u32_le(const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline uint64_t get_u64_le(const uint8_t *p)
{
  uint64_t v = 0;
  v |= (uint64_t)p[0];
  v |= (uint64_t)p[1] << 8;
  v |= (uint64_t)p[2] << 16;
  v |= (uint64_t)p[3] << 24;
  v |= (uint64_t)p[4] << 32;
  v |= (uint64_t)p[5] << 40;
  v |= (uint64_t)p[6] << 48;
  v |= (uint64_t)p[7] << 56;
  return v;
}

static HAL_StatusTypeDef wait_tx_free(uint32_t timeout_ms)
{
  uint32_t t0 = HAL_GetTick();
  while (HAL_CAN_GetTxMailboxesFreeLevel(s_hcan) == 0U) {
    if (HAL_GetTick() - t0 > timeout_ms) return HAL_TIMEOUT;
  }
  return HAL_OK;
}

static HAL_StatusTypeDef send_std(uint16_t std_id, uint8_t dlc, uint8_t rtr, const uint8_t data[8])
{
  if (!s_hcan) return HAL_ERROR;

  HAL_StatusTypeDef st = wait_tx_free(50);
  if (st != HAL_OK) return st;

  CAN_TxHeaderTypeDef h = {0};
  h.IDE = CAN_ID_STD;
  h.StdId = std_id;
  h.RTR = rtr;
  h.DLC = dlc;
  h.TransmitGlobalTime = DISABLE;

  uint32_t mbox = 0;
  uint8_t d[8] = {0};
  if (data && dlc > 0) memcpy(d, data, (dlc <= 8) ? dlc : 8);

  return HAL_CAN_AddTxMessage(s_hcan, &h, d, &mbox);
}

//
//static HAL_StatusTypeDef send_std(uint16_t std_id, uint8_t dlc, uint8_t rtr, const uint8_t data[8])
//{
//  if (!s_hcan) return HAL_ERROR;
//
//  CAN_TxHeaderTypeDef h = {0};
//  h.IDE = CAN_ID_STD;
//  h.StdId = std_id;
//  h.RTR = rtr;
//  h.DLC = dlc;
//  h.TransmitGlobalTime = DISABLE;
//
//  uint32_t mbox = 0;
//  uint8_t d[8] = {0};
//  if (data && dlc > 0) memcpy(d, data, (dlc <= 8) ? dlc : 8);
//
//  return HAL_CAN_AddTxMessage(s_hcan, &h, d, &mbox);
//}

/* ============================================================================
 * Public API
 * ============================================================================
 */
void DCDC_Init(CAN_HandleTypeDef *hcan)
{
  s_hcan = hcan;

  memset((void*)&s_meas1, 0, sizeof(s_meas1));
  memset((void*)&s_meas2, 0, sizeof(s_meas2));
  memset((void*)&s_meas3, 0, sizeof(s_meas3));
  memset((void*)&s_stat1, 0, sizeof(s_stat1));
  memset((void*)&s_que_ide, 0, sizeof(s_que_ide));
  memset((void*)&s_ems_ser, 0, sizeof(s_ems_ser));
  memset((void*)&s_fw_ver,  0, sizeof(s_fw_ver));

  s_has_meas1 = s_has_meas2 = s_has_meas3 = s_has_stat1 = false;
  s_has_que_ide = s_has_ems_ser = s_has_fw_ver = false;
}

/* CONFIG: 2 bytes. Byte0=BAUDRATE, Byte1=FRAME_FORMAT */
HAL_StatusTypeDef DCDC_SendConfig(DCDC_BaudrateCode_t baud, DCDC_FrameFormatCode_t fmt)
{
  uint8_t d[8] = {0};
  d[0] = (uint8_t)baud;
  d[1] = (uint8_t)fmt;
  return send_std((uint16_t)DCDC_ID_CONFIG, 2, CAN_RTR_DATA, d);
}

/* CYCLE: 6 bytes. bytes0-3 CAN_ID, bytes4-5 CYCLE_TIME(ms) */
HAL_StatusTypeDef DCDC_RequestCycle(uint32_t can_id_to_cycle, uint16_t cycle_time_ms)
{
  uint8_t d[8] = {0};
  put_u32_le(&d[0], can_id_to_cycle);
  put_u16_le(&d[4], cycle_time_ms);
  return send_std((uint16_t)DCDC_ID_CYCLE, 6, CAN_RTR_DATA, d);
}

/* ID_MAP: 8 bytes. bytes0-3 Default-ID, bytes4-7 New-ID */
HAL_StatusTypeDef DCDC_SendIdMap(uint32_t default_id, uint32_t new_id)
{
  uint8_t d[8] = {0};
  put_u32_le(&d[0], default_id);
  put_u32_le(&d[4], new_id);
  return send_std((uint16_t)DCDC_ID_ID_MAP, 8, CAN_RTR_DATA, d);
}

/* RESET_ID_MAP: 2 bytes code 0x148A */
HAL_StatusTypeDef DCDC_SendResetIdMap(void)
{
  uint8_t d[8] = {0};
  put_u16_le(&d[0], DCDC_RESET_IDMAP_CODE);
  return send_std((uint16_t)DCDC_ID_RESET_IDMAP, 2, CAN_RTR_DATA, d);
}

/* SLEEP_MODE: 4 bytes. bytes0-1 SLEEP_TIME (factor 10s), bytes2-3 CODE (0xFEDC) */
HAL_StatusTypeDef DCDC_SendSleepMode(uint16_t sleep_time_seconds)
{
  uint16_t sleep_time_10s = (uint16_t)(sleep_time_seconds / 10U); /* floor */
  uint8_t d[8] = {0};
  put_u16_le(&d[0], sleep_time_10s);
  put_u16_le(&d[2], DCDC_SLEEP_MODE_CODE);
  return send_std((uint16_t)DCDC_ID_SLEEP_MODE, 4, CAN_RTR_DATA, d);
}

/* SET_1: 8 bytes U_HV_BUS_Set, I_LV_Neg_Set, U_LV_Set, I_LV_Pos_Set (all LE) */
HAL_StatusTypeDef DCDC_SendSet1(const DCDC_Set1_t *set1)
{
  if (!set1) return HAL_ERROR;
  uint8_t d[8] = {0};
  put_u16_le(&d[0], set1->u_hv_bus_set_mV);
  put_i16_le(&d[2], set1->i_lv_neg_set_mA);
  put_u16_le(&d[4], set1->u_lv_set_mV);
  put_i16_le(&d[6], set1->i_lv_pos_set_mA);
  return send_std((uint16_t)DCDC_ID_SET_1, 8, CAN_RTR_DATA, d);
}

/* SET_2: 8 bytes U_Chg_Hyst_Set, T_Chg_Del_Set, P_Chg_Set, P_DisChg_Set */
HAL_StatusTypeDef DCDC_SendSet2(const DCDC_Set2_t *set2)
{
  if (!set2) return HAL_ERROR;
  uint8_t d[8] = {0};
  put_u16_le(&d[0], set2->u_chg_hyst_set_mV);
  /* doc: factor 10 ms, and range given in ms. store ms, convert to 10ms units */
  put_u16_le(&d[2], (uint16_t)(set2->t_chg_del_set_ms / 10U));
  put_i16_le(&d[4], set2->p_chg_set_W);
  put_i16_le(&d[6], set2->p_dischg_set_W);
  return send_std((uint16_t)DCDC_ID_SET_2, 8, CAN_RTR_DATA, d);
}

/* Generic "read request": send Remote Frame (RTR) for a given ID. */
HAL_StatusTypeDef DCDC_RequestRead_STD(uint16_t std_id, uint8_t dlc)
{
  return send_std(std_id, dlc, CAN_RTR_REMOTE, NULL);
}

/* ============================================================================
 * RX decode hook
 * ============================================================================
 */
static void decode_stat1(DCDC_Stat1_t *s)
{
  /* STAT_1 bit layout shown in Table 35 frame layout */
  const uint8_t b0 = s->b[0];
  const uint8_t b1 = s->b[1];
  const uint8_t b2 = s->b[2];
  const uint8_t b3 = s->b[3];
  const uint8_t b4 = s->b[4];
  const uint8_t b5 = s->b[5];

  /* Byte0: system status */
  s->sys_sleepmode = (b0 & (1u << 2)) ? true : false; /* Sys_Sleepmode */
  s->sys_inrush_ok = (b0 & (1u << 1)) ? true : false; /* Sys_Inrush_OK */
  s->sys_chg       = (b0 & (1u << 0)) ? true : false; /* Sys_CHG */

  /* Byte1: system errors */
  s->sys_overtemp  = (b1 & (1u << 0)) ? true : false; /* Sys_Overtemp */
  s->sys_undertemp = (b1 & (1u << 1)) ? true : false; /* Sys_Undertemp */
  s->sys_ovp_cap   = (b1 & (1u << 4)) ? true : false; /* Sys_OVP_CAP */
  s->sys_uvp_cap   = (b1 & (1u << 5)) ? true : false; /* Sys_UVP_CAP */
  s->sys_ovp_hv    = (b1 & (1u << 7)) ? true : false; /* Sys_OVP_HV */

  /* Byte2: ABC status */
  s->abc_run       = (b2 & (1u << 0)) ? true : false;
  s->abc_latchoff  = (b2 & (1u << 1)) ? true : false;
  s->abc_cycleoff  = (b2 & (1u << 2)) ? true : false;
  s->abc_pg        = (b2 & (1u << 3)) ? true : false;

  /* Byte3: ABC errors */
  s->abc_overtemp  = (b3 & (1u << 0)) ? true : false;

  /* Byte4: D status */
  s->d_run         = (b4 & (1u << 0)) ? true : false;
  s->d_latchoff    = (b4 & (1u << 1)) ? true : false;
  s->d_cycleoff    = (b4 & (1u << 2)) ? true : false;
  s->d_pg          = (b4 & (1u << 3)) ? true : false;

  /* Byte5: D errors */
  s->d_overtemp    = (b5 & (1u << 0)) ? true : false;
  s->d_uvp_cap     = (b5 & (1u << 1)) ? true : false;
}

void DCDC_OnRx(const CAN_RxHeaderTypeDef *hdr, const uint8_t data[8])
{
  if (!hdr || !data) return;
  if (hdr->IDE != CAN_ID_STD) return;

  const uint16_t id = hdr->StdId;
  const uint8_t  dlc = hdr->DLC;

  /* MEAS_1: 6 bytes (accept >=6; device may pad) */
  if (id == (uint16_t)DCDC_ID_MEAS_1 && dlc >= 6)
  {	s_last_ms_meas1 = HAL_GetTick();
    s_meas1.temp_abc_C = get_i16_le(&data[0]);
    s_meas1.temp_d_C   = get_i16_le(&data[2]);
    s_meas1.temp_amb_C = get_i16_le(&data[4]);
    s_meas1.dlc_observed = dlc;
    s_has_meas1 = true;
    return;
  }

  /* MEAS_2: 8 bytes */
  if (id == (uint16_t)DCDC_ID_MEAS_2 && dlc >= 8)
  {	s_last_ms_meas2 = HAL_GetTick();
    const uint16_t u_lv_abc_raw = get_u16_le(&data[0]);
    const int16_t  i_lv_abc_raw = get_i16_le(&data[2]);
    const uint16_t u_lv_d_raw   = get_u16_le(&data[4]);
    const uint16_t i_lv_d_raw   = get_u16_le(&data[6]);

    /* factor 10mV/bit and 10mA/bit */
    s_meas2.u_lv_abc_V = (float)u_lv_abc_raw * 10.0f / 1000.0f;
    s_meas2.i_lv_abc_A = (float)i_lv_abc_raw * 10.0f / 1000.0f;
    s_meas2.u_lv_d_V   = (float)u_lv_d_raw   * 10.0f / 1000.0f;
    s_meas2.i_lv_d_A   = (float)i_lv_d_raw   * 10.0f / 1000.0f;
    s_meas2.dlc_observed = dlc;
    s_has_meas2 = true;
    return;
  }

  /* MEAS_3: 6 bytes (accept >=6) */
  if (id == (uint16_t)DCDC_ID_MEAS_3 && dlc >= 6)
  {	s_last_ms_meas3 = HAL_GetTick();
    const uint16_t u_hv_chg_raw = get_u16_le(&data[0]);
    const uint16_t u_hv_bus_raw = get_u16_le(&data[2]);
    const int16_t  i_hv_raw     = get_i16_le(&data[4]);

    s_meas3.u_hv_chg_V      = (float)u_hv_chg_raw * 10.0f / 1000.0f;
    s_meas3.u_hv_bus_V      = (float)u_hv_bus_raw * 10.0f / 1000.0f;
    s_meas3.i_hv_abc_calc_A = (float)i_hv_raw     * 10.0f / 1000.0f;
    s_meas3.dlc_observed = dlc;
    s_has_meas3 = true;
    return;
  }

  /* STAT_1: 6 bytes (accept >=6) */
  if (id == (uint16_t)DCDC_ID_STAT_1 && dlc >= 6)
  {
    for (int i = 0; i < 6; i++) s_stat1.b[i] = data[i];
    s_stat1.dlc_observed = dlc;
    decode_stat1(&s_stat1);
    s_has_stat1 = true;
    return;
  }

  /* SET_1 (readback possible): 8 bytes */
  if (id == (uint16_t)DCDC_ID_SET_1 && dlc >= 8)
  {
    /* Not stored as "latest set" by default; add if you want. */
    return;
  }

  /* SET_2 (readback possible): 8 bytes */
  if (id == (uint16_t)DCDC_ID_SET_2 && dlc >= 8)
  {
    return;
  }

  /* QUE_IDE / EMS_SER / FW_VERSION are 8-byte 64-bit values */
  if (id == (uint16_t)DCDC_ID_QUE_IDE && dlc >= 8)
  {
    s_que_ide.value_le = get_u64_le(&data[0]);
    s_que_ide.dlc_observed = dlc;
    s_has_que_ide = true;
    return;
  }

  if (id == (uint16_t)DCDC_ID_EMS_SER && dlc >= 8)
  {
    s_ems_ser.value_le = get_u64_le(&data[0]);
    s_ems_ser.dlc_observed = dlc;
    s_has_ems_ser = true;
    return;
  }

  if (id == (uint16_t)DCDC_ID_FW_VERSION && dlc >= 8)
  {
    s_fw_ver.value_le = get_u64_le(&data[0]);
    s_fw_ver.dlc_observed = dlc;
    s_has_fw_ver = true;
    return;
  }
}

/* ============================================================================
 * Getters
 * ============================================================================
 */
bool DCDC_GetMeas1(DCDC_Meas1_t *out) { if (!out || !s_has_meas1) return false; *out = s_meas1; return true; }
bool DCDC_GetMeas2(DCDC_Meas2_t *out) { if (!out || !s_has_meas2) return false; *out = s_meas2; return true; }
bool DCDC_GetMeas3(DCDC_Meas3_t *out) { if (!out || !s_has_meas3) return false; *out = s_meas3; return true; }
bool DCDC_GetStat1(DCDC_Stat1_t *out) { if (!out || !s_has_stat1) return false; *out = s_stat1; return true; }

bool DCDC_GetQueIde(DCDC_U64Frame_t *out) { if (!out || !s_has_que_ide) return false; *out = s_que_ide; return true; }
bool DCDC_GetEmsSer(DCDC_U64Frame_t *out) { if (!out || !s_has_ems_ser) return false; *out = s_ems_ser; return true; }
bool DCDC_GetFwVersion(DCDC_U64Frame_t *out){ if (!out || !s_has_fw_ver ) return false; *out = s_fw_ver;  return true; }

HAL_StatusTypeDef DCDC_FilterAcceptAll(CAN_HandleTypeDef *hcan, uint8_t filter_bank, uint8_t fifo)
{
  CAN_FilterTypeDef f = {0};
  f.FilterActivation = CAN_FILTER_ENABLE;
  f.FilterBank = filter_bank;
  f.FilterFIFOAssignment = (fifo == 0) ? CAN_FILTER_FIFO0 : CAN_FILTER_FIFO1;
  f.FilterMode = CAN_FILTERMODE_IDMASK;
  f.FilterScale = CAN_FILTERSCALE_32BIT;

  /* accept all: mask=0 */
  f.FilterIdHigh = 0x0000;
  f.FilterIdLow  = 0x0000;
  f.FilterMaskIdHigh = 0x0000;
  f.FilterMaskIdLow  = 0x0000;

  f.SlaveStartFilterBank = 20; /* safe default for dual-CAN parts */
  return HAL_CAN_ConfigFilter(hcan, &f);
}

HAL_StatusTypeDef DCDC_FilterOnlyStdId(CAN_HandleTypeDef *hcan, uint16_t std_id,
                                      uint8_t filter_bank, uint8_t fifo)
{
  CAN_FilterTypeDef f = {0};
  f.FilterActivation = CAN_FILTER_ENABLE;
  f.FilterBank = filter_bank;
  f.FilterFIFOAssignment = (fifo == 0) ? CAN_FILTER_FIFO0 : CAN_FILTER_FIFO1;
  f.FilterMode = CAN_FILTERMODE_IDMASK;
  f.FilterScale = CAN_FILTERSCALE_32BIT;

  /* For STD ID in 32-bit filter, shift by 5 */
  f.FilterIdHigh     = (uint16_t)(std_id << 5);
  f.FilterIdLow      = 0x0000;
  f.FilterMaskIdHigh = (uint16_t)(0x7FF << 5);
  f.FilterMaskIdLow  = 0x0000;

  f.SlaveStartFilterBank = 20;
  return HAL_CAN_ConfigFilter(hcan, &f);
}

HAL_StatusTypeDef DCDC_StartTelemetryDefault(float rate_hz)
{
  /* Convert Hz -> ms, clamp to sensible bounds.
   * Your manual lists CYCLE_TIME in milliseconds; device often supports down to ~25ms,
   * but for safety we clamp to [50ms .. 60000ms] unless you want faster.
   */
  if (rate_hz <= 0.0f) rate_hz = 1.0f;

  float period_ms_f = 1000.0f / rate_hz;

  if (period_ms_f < 50.0f)    period_ms_f = 50.0f;     /* 20 Hz max */
  if (period_ms_f > 60000.0f) period_ms_f = 60000.0f;  /* 1/min min */

  uint16_t period_ms = (uint16_t)(period_ms_f + 0.5f);

  HAL_StatusTypeDef st;

  st = DCDC_RequestCycle(DCDC_ID_MEAS_1, period_ms);
  if (st != HAL_OK) return st;

  st = DCDC_RequestCycle(DCDC_ID_MEAS_2, period_ms);
  if (st != HAL_OK) return st;

  st = DCDC_RequestCycle(DCDC_ID_MEAS_3, period_ms);
  if (st != HAL_OK) return st;

  st = DCDC_RequestCycle(DCDC_ID_STAT_1, period_ms);
  return st;
}
bool DCDC_GetMonitor(DCDC_Monitor_t *out)
{
  if (!out) return false;

  DCDC_Monitor_t m = {0};

  /* MEAS_1 */
  if (s_has_meas1) {
    m.temp_abc_C = s_meas1.temp_abc_C;
    m.temp_d_C   = s_meas1.temp_d_C;
    m.temp_amb_C = s_meas1.temp_amb_C;

    m.dlc_meas1 = s_meas1.dlc_observed;
    m.last_rx_ms_meas1 = s_last_ms_meas1;
  }

  /* MEAS_2 mapping:
     u_lv_abc_V / i_lv_abc_A = Port B sense
     u_lv_d_V / i_lv_d_A     = 24V output
  */
  if (s_has_meas2) {
    m.u_portB_sense_V = s_meas2.u_lv_abc_V;
    m.i_portB_A       = s_meas2.i_lv_abc_A;

    m.u_24V_V = s_meas2.u_lv_d_V;
    m.i_24V_A = s_meas2.i_lv_d_A;

    m.dlc_meas2 = s_meas2.dlc_observed;
    m.last_rx_ms_meas2 = s_last_ms_meas2;
  }

  /* MEAS_3 mapping:
     u_hv_chg_V = Port C
     u_hv_bus_V = Port A
     i_hv_abc_calc_A = Port A current
  */
  if (s_has_meas3) {
    m.u_portC_V = s_meas3.u_hv_chg_V;
    m.u_portA_V = s_meas3.u_hv_bus_V;
    m.i_portA_calc_A = s_meas3.i_hv_abc_calc_A;

    m.dlc_meas3 = s_meas3.dlc_observed;
    m.last_rx_ms_meas3 = s_last_ms_meas3;
  }

  *out = m;

  /* “has” can be inferred from DLC != 0, since you store dlc_measX */
  return (m.dlc_meas1 || m.dlc_meas2 || m.dlc_meas3);
}

HAL_StatusTypeDef DCDC_SendSet1_Eng(const DCDC_Set1_Eng_t *s)
{
  if (!s) return HAL_ERROR;

  int32_t uA = (int32_t)(s->u_portA_set_V * 100.0f + 0.5f);  // 10mV units
  int32_t uB = (int32_t)(s->u_portB_set_V * 100.0f + 0.5f);
  int32_t iP = (int32_t)(s->i_portB_pos_A * 100.0f + (s->i_portB_pos_A>=0?0.5f:-0.5f)); // 10mA units
  int32_t iN = (int32_t)(s->i_portB_neg_A * 100.0f + (s->i_portB_neg_A>=0?0.5f:-0.5f));

  /* Datasheet limits in raw units */
  if (uA < 3800 || uA > 5000) return HAL_ERROR;
  if (uB <  600 || uB > 5000) return HAL_ERROR;
  if (iP < 1500 || iP > 10000) return HAL_ERROR;
  if (iN < -8500 || iN > -1500) return HAL_ERROR;

  DCDC_Set1_t r = {
    .u_hv_bus_set_mV = (uint16_t)uA,
    .i_lv_neg_set_mA = (int16_t)iN,
    .u_lv_set_mV     = (uint16_t)uB,
    .i_lv_pos_set_mA = (int16_t)iP,
  };
  return DCDC_SendSet1(&r);
}

HAL_StatusTypeDef DCDC_SendSet2_Eng(const DCDC_Set2_Eng_t *s)
{
  if (!s) return HAL_ERROR;

  int32_t uH = (int32_t)(s->u_chg_hyst_V * 100.0f + 0.5f); // 10mV units
  if (uH < 90 || uH > 500) return HAL_ERROR;

  if (s->t_chg_delay_ms < 100 || s->t_chg_delay_ms > 5000) return HAL_ERROR;
  if (s->p_chg_W < 500 || s->p_chg_W > 5000) return HAL_ERROR;
  if (s->p_dischg_W > -300 || s->p_dischg_W < -3000) return HAL_ERROR;

  DCDC_Set2_t r = {
    .u_chg_hyst_set_mV = (uint16_t)uH,
    .t_chg_del_set_ms  = s->t_chg_delay_ms,  // your SendSet2 converts ms -> 10ms units internally
    .p_chg_set_W       = s->p_chg_W,
    .p_dischg_set_W    = s->p_dischg_W,
  };
  return DCDC_SendSet2(&r);
}


