/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_COMMON_H_
#define LPP_COMMON_H_

#include "common/utils/LOG/log.h"
#include "common/utils/ds/byte_array.h"
#include "common/utils/eq_check.h"
#include "lpp_includes.h"
#include "lpp_messages_types.h"

// optional INTEGER/ENUMERATED: absent stays NULL, otherwise range-checked and copied to the typed field.
// Returns false from the calling function if out of range.
#define _LPP_DECODE_OPTIONAL(in, min, max, out)                                            \
  do {                                                                                     \
    if ((in) != NULL) {                                                                    \
      AssertError(*(in) >= (min) && *(in) <= (max), return false, "%s out of range", #in); \
      (out) = malloc_or_fail(sizeof(*(out)));                                              \
      *(out) = *(in);                                                                      \
    }                                                                                      \
  } while (0)

/// UE side receive/response LPP message context
typedef struct lpp_ue_info_s {
  lpp_nr_dl_tdoa_provide_capabilities_t *dl_tdoa;
  lpp_nr_multi_rtt_provide_capabilities_t *multi_rtt;
  // UE timing measurements
  lpp_nr_dl_tdoa_signal_measurement_information_t *dl_tdoa_measurements;
  lpp_nr_multi_rtt_signal_measurement_information_t *multi_rtt_measurements;
  uint8_t sequence_number;
  byte_array_t response;
} lpp_ue_info_t;

typedef int (*lpp_message_decoded_callback)(lpp_ue_info_t *info, const LPP_LPP_Message_t *pdu);
bool decode_lpp_header(lpp_header_t *out, const LPP_LPP_Message_t *pdu);
LPP_LPP_Message_t encode_lpp_header(const lpp_header_t *header, LPP_LPP_MessageBody__c1_PR type);
void free_lpp_header(lpp_header_t *header);
#ifdef ENABLE_TESTS
bool eq_lpp_header(const lpp_header_t *a, const lpp_header_t *b);
#endif
LPP_LPP_MessageBody__c1_PR get_lpp_message_type(const LPP_LPP_Message_t *pdu);

#endif /* LPP_COMMON_H_ */
