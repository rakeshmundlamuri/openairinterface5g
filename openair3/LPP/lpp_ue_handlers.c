/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_handlers.h"
#include <string.h>
#include "common/utils/assertions.h"
#include "common/utils/utils.h"
#include "lpp_ue_capability_transfer.h"
#include "lpp_ue_decoder.h"
#include "lpp_ue_location_information_transfer.h"

/* Handlers matrix, indexed by the choice of the LPP message body. Only procedures of the target device are present here */
static const lpp_message_decoded_callback lpp_ue_messages_callback[] = {
    0, // LPP_LPP_MessageBody__c1_PR_NOTHING
    lpp_ue_handle_request_capabilities, // LPP_LPP_MessageBody__c1_PR_requestCapabilities
    0, // LPP_LPP_MessageBody__c1_PR_provideCapabilities
    0, // LPP_LPP_MessageBody__c1_PR_requestAssistanceData
    0, // LPP_LPP_MessageBody__c1_PR_provideAssistanceData
    lpp_ue_handle_request_location_information, // LPP_LPP_MessageBody__c1_PR_requestLocationInformation
    0, // LPP_LPP_MessageBody__c1_PR_provideLocationInformation
    0, // LPP_LPP_MessageBody__c1_PR_abort
    0, // LPP_LPP_MessageBody__c1_PR_error
};

int lpp_ue_handle_message(lpp_ue_info_t *info, const uint8_t *data, uint32_t length)
{
  DevAssert(info != NULL);
  DevAssert(data != NULL);
  LPP_LPP_Message_t pdu;
  memset(&pdu, 0, sizeof(pdu));
  int ret = 0;

  if (lpp_ue_decode_pdu(&pdu, data, length) < 0) {
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &pdu);
    return -1;
  }

  const LPP_LPP_MessageBody__c1_PR type = get_lpp_message_type(&pdu);
  if (type == LPP_LPP_MessageBody__c1_PR_NOTHING) {
    // nothing to do
  } else if (type >= sizeofArray(lpp_ue_messages_callback) || lpp_ue_messages_callback[type] == NULL) {
    LOG_W(NAS, "No handler for LPP message type %d\n", (int)type);
  } else {
    ret = lpp_ue_messages_callback[type](info, &pdu);
  }

  ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &pdu);
  return ret;
}
