/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_capability_transfer.h"
#include <string.h>
#include "common/utils/assertions.h"
#include "common/utils/oai_asn1.h"
#include "common/utils/utils.h"

int decode_lpp_request_capabilities(lpp_request_capabilities_t *out, const LPP_LPP_Message_t *pdu)
{
  DevAssert(out != NULL);
  memset(out, 0, sizeof(*out));
  AssertError(get_lpp_message_type(pdu) == LPP_LPP_MessageBody__c1_PR_requestCapabilities, return -1, "not a Request Capabilities");
  if (!decode_lpp_header(&out->header, pdu))
    return -1;
  const LPP_RequestCapabilities_t *req = pdu->lpp_MessageBody->choice.c1->choice.requestCapabilities;
  AssertError(req->criticalExtensions.present == LPP_RequestCapabilities__criticalExtensions_PR_c1
                  && req->criticalExtensions.choice.c1 != NULL
                  && req->criticalExtensions.choice.c1->present
                         == LPP_RequestCapabilities__criticalExtensions__c1_PR_requestCapabilities_r9,
              return -1,
              "unsupported criticalExtensions");
  const LPP_RequestCapabilities_r9_IEs_t *ies = req->criticalExtensions.choice.c1->choice.requestCapabilities_r9;
  out->nr_dl_tdoa = ies != NULL && ies->ext2 != NULL && ies->ext2->nr_DL_TDOA_RequestCapabilities_r16 != NULL;
  out->nr_multi_rtt = ies != NULL && ies->ext2 != NULL && ies->ext2->nr_Multi_RTT_RequestCapabilities_r16 != NULL;
  return 0;
}

void free_lpp_request_capabilities(lpp_request_capabilities_t *msg)
{
  DevAssert(msg != NULL);
  free_lpp_header(&msg->header);
}

int lpp_ue_handle_request_capabilities(lpp_ue_info_t *info, const LPP_LPP_Message_t *pdu)
{
  DevAssert(info->response.buf == NULL);
  lpp_request_capabilities_t req = {0};
  if (decode_lpp_request_capabilities(&req, pdu) < 0) {
    LOG_E(NAS, "Invalid LPP Request Capabilities\n");
    return -1;
  }
  LOG_I(NAS,
        "LPP Request Capabilities received, transaction %d, NR DL-TDOA %srequested, NR Multi-RTT %srequested\n",
        req.header.transaction_number,
        req.nr_dl_tdoa ? "" : "not ",
        req.nr_multi_rtt ? "" : "not ");
  free_lpp_request_capabilities(&req);
  return 0;
}

#ifdef ENABLE_TESTS
LPP_LPP_Message_t encode_lpp_request_capabilities(const lpp_request_capabilities_t *in)
{
  LPP_LPP_Message_t out = encode_lpp_header(&in->header, LPP_LPP_MessageBody__c1_PR_requestCapabilities);
  struct LPP_LPP_MessageBody__c1 *c1 = out.lpp_MessageBody->choice.c1;
  asn1cCalloc(c1->choice.requestCapabilities, req);
  req->criticalExtensions.present = LPP_RequestCapabilities__criticalExtensions_PR_c1;
  asn1cCalloc(req->criticalExtensions.choice.c1, crit);
  crit->present = LPP_RequestCapabilities__criticalExtensions__c1_PR_requestCapabilities_r9;
  // Only NR DL-TDOA and NR Multi-RTT methods OPTIONAL elements are supported
  crit->choice.requestCapabilities_r9 = calloc_or_fail(1, sizeof(*crit->choice.requestCapabilities_r9));
  if (in->nr_dl_tdoa || in->nr_multi_rtt) {
    asn1cCalloc(crit->choice.requestCapabilities_r9->ext2, ext2);
    if (in->nr_dl_tdoa)
      ext2->nr_DL_TDOA_RequestCapabilities_r16 = calloc_or_fail(1, sizeof(*ext2->nr_DL_TDOA_RequestCapabilities_r16));
    if (in->nr_multi_rtt)
      ext2->nr_Multi_RTT_RequestCapabilities_r16 = calloc_or_fail(1, sizeof(*ext2->nr_Multi_RTT_RequestCapabilities_r16));
  }
  return out;
}

bool eq_lpp_request_capabilities(const lpp_request_capabilities_t *a, const lpp_request_capabilities_t *b)
{
  _EQ_CHECK_INT(a->nr_dl_tdoa, b->nr_dl_tdoa);
  _EQ_CHECK_INT(a->nr_multi_rtt, b->nr_multi_rtt);
  return eq_lpp_header(&a->header, &b->header);
}
#endif
