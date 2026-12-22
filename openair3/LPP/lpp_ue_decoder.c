/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_decoder.h"
#include "common/utils/assertions.h"
#include "per_decoder.h"
#include "xer_encoder.h"

int lpp_ue_decode_pdu(LPP_LPP_Message_t *pdu, const uint8_t *const buffer, const uint32_t length)
{
  DevAssert(pdu != NULL);
  DevAssert(buffer != NULL);
  asn_codec_ctx_t st = {.max_stack_size = 100 * 1000};
  asn_dec_rval_t dec_ret = uper_decode_complete(&st, &asn_DEF_LPP_LPP_Message, (void **)&pdu, buffer, length);
  if (dec_ret.code != RC_OK) {
    LOG_E(NAS, "Failed to decode LPP message (%u bytes)\n", length);
    return -1;
  }
  if (LOG_DEBUGFLAG(DEBUG_ASN1)) {
    LOG_E(NAS, "----------------- ASN1 DECODER PRINT START----------------- \n");
    xer_fprint(stdout, &asn_DEF_LPP_LPP_Message, pdu);
    LOG_E(NAS, "----------------- ASN1 DECODER PRINT END ----------------- \n");
  }
  return 0;
}
