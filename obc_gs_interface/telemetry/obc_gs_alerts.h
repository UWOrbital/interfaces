#pragma once

#include <stdint.h>

// Stable protocol IDs: append new alerts without renumbering existing entries.
typedef enum { UnderVoltageAlert = 0, LoadSwitchActivatedAlert = 1, ALERT_ID_COUNT } AlertID;
typedef enum { CLEARED = 0, SET = 1 } Status;

// Context is an alert-specific byte format agreed by sender and receiver.
// A fixed-size wire payload keeps telemetry records bounded and self-contained.
#define ALERT_DATA_MAX_SIZE 16U

typedef struct {
  AlertID alert_id;
  Status status;
  uint8_t data_len;
  uint8_t data[ALERT_DATA_MAX_SIZE];
} telemetry_alert_message_t;
