/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_encoder.h"
#include "common/utils/assertions.h"
#include "per_encoder.h"
#include "xer_encoder.h"

int lpp_ue_encode_pdu(LPP_LPP_Message_t *pdu, uint8_t **buffer, uint32_t *length)
{
  DevAssert(pdu != NULL);
  DevAssert(buffer != NULL && length != NULL);

  if (LOG_DEBUGFLAG(DEBUG_ASN1)) {
    xer_fprint(stdout, &asn_DEF_LPP_LPP_Message, pdu);
  }

  char errbuf[1024];
  size_t errlen = sizeof(errbuf);
  int ret = asn_check_constraints(&asn_DEF_LPP_LPP_Message, pdu, errbuf, &errlen);
  AssertFatal(ret == 0, "asn_check_constraints() failed: %s\n", errbuf);

  asn_encode_to_new_buffer_result_t res = asn_encode_to_new_buffer(NULL, ATS_UNALIGNED_BASIC_PER, &asn_DEF_LPP_LPP_Message, pdu);
  ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, pdu);
  if (res.result.encoded <= 0) {
    LOG_E(NAS, "Failed to encode LPP message\n");
    return -1;
  }
  *buffer = res.buffer;
  *length = res.result.encoded;
  return 0;
}
