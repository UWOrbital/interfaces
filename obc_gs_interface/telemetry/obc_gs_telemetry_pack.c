#include "obc_gs_telemetry_pack.h"
#include "obc_gs_telemetry_data.h"
#include "obc_gs_telemetry_id.h"
#include "data_pack_utils.h"
#include "obc_gs_errors.h"

#include <stddef.h>
#include <stdint.h>

/* Declare all pack functions for telemetry data */
static void packObcTemp(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset);
static void packObcState(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset);
static void packAlert(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset);

static void packPong(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset);

typedef void (*telemetry_pack_func_t)(const telemetry_data_t *, uint8_t *, uint32_t *);

static const telemetry_pack_func_t telemPackFns[] = {
    [TELEM_OBC_TEMP] = packObcTemp,
    [TELEM_OBC_STATE] = packObcState,
    [TELEM_PONG] = packPong,
    [TELEM_ALERT] = packAlert,
};

obc_gs_error_code_t packTelemetry(const telemetry_data_t *data, uint8_t *buffer, size_t len, uint32_t *numPacked) {
  if (data == NULL || buffer == NULL || numPacked == NULL) {
    return OBC_GS_ERR_CODE_INVALID_ARG;
  }

  if (len < MAX_TELEMETRY_DATA_SIZE) {
    return OBC_GS_ERR_CODE_BUFF_TOO_SMALL;
  }

  if ((unsigned)data->id >= sizeof(telemPackFns) / sizeof(telemPackFns[0]) || telemPackFns[data->id] == NULL) {
    return OBC_GS_ERR_CODE_INVALID_ARG;
  }

  if (data->id == TELEM_ALERT &&
      ((unsigned)data->alert.alert_id >= ALERT_ID_COUNT ||
       (data->alert.status != CLEARED && data->alert.status != SET) || data->alert.data_len > ALERT_DATA_MAX_SIZE)) {
    return OBC_GS_ERR_CODE_INVALID_ARG;
  }

  uint32_t offset = 0;

  // Pack the telemetry ID
  packUint8(data->id, buffer, &offset);

  // Pack the timestamp
  packUint32(data->timestamp, buffer, &offset);

  // Pack the telemetry parameters
  telemPackFns[data->id](data, buffer, &offset);

  *numPacked = offset;

  return OBC_GS_ERR_CODE_SUCCESS;
}

static void packObcTemp(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset) {
  packFloat(data->obcTemp, buffer, offset);
}

static void packObcState(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset) {
  packUint8(data->obcState, buffer, offset);
}

static void packPong(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset) {
  // Nothing to pack
}

// Wire format: telemetry ID, timestamp, alert ID, state, context length,
// then 16 context bytes. Unused bytes are always zero, never uninitialized memory.
static void packAlert(const telemetry_data_t *data, uint8_t *buffer, uint32_t *offset) {
  packUint8((uint8_t)data->alert.alert_id, buffer, offset);
  packUint8((uint8_t)data->alert.status, buffer, offset);
  packUint8(data->alert.data_len, buffer, offset);
  for (size_t i = 0; i < ALERT_DATA_MAX_SIZE; ++i) {
    packUint8(i < data->alert.data_len ? data->alert.data[i] : 0, buffer, offset);
  }
}
