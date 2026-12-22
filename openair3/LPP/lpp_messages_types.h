/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_MESSAGES_TYPES_H_
#define LPP_MESSAGES_TYPES_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum { LPP_INITIATOR_LOCATION_SERVER, LPP_INITIATOR_TARGET_DEVICE } lpp_initiator_t;

/// LPP-Message header
typedef struct {
  // Transaction initiator
  lpp_initiator_t initiator;
  // Transaction number
  uint8_t transaction_number;
  // Last message of the transaction
  bool end_transaction;
  // Sequence number, NULL if absent
  uint8_t *sequence_number;
  // Acknowledgement requested
  bool ack_requested;
  // Acknowledged sequence number, NULL if absent
  uint8_t *ack_indicator;
} lpp_header_t;

/// RequestCapabilities
typedef struct {
  lpp_header_t header;
  // NR DL-TDOA capabilities requested
  bool nr_dl_tdoa;
  // NR Multi-RTT capabilities requested
  bool nr_multi_rtt;
} lpp_request_capabilities_t;

#endif /* LPP_MESSAGES_TYPES_H_ */
