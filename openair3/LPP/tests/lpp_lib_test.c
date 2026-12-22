/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include "common/utils/assertions.h"
#include "common/utils/oai_asn1.h"
#include "common/utils/utils.h"
#include "lpp_ue_capability_transfer.h"
#include "lpp_ue_decoder.h"
#include "lpp_ue_encoder.h"

/** @brief Test LPP Request Capabilities enc/dec; decoding must fail on a truncated message */
static void test_lpp_request_capabilities(void)
{
  const lpp_request_capabilities_t variants[] = {
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER, .transaction_number = 9}},
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER, .transaction_number = 9}, .nr_dl_tdoa = true},
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER, .transaction_number = 9}, .nr_multi_rtt = true},
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER, .transaction_number = 255}, .nr_dl_tdoa = true, .nr_multi_rtt = true},
      {.header = {.initiator = LPP_INITIATOR_TARGET_DEVICE, .transaction_number = 0, .end_transaction = true}},
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER,
                  .transaction_number = 3,
                  .sequence_number = &(uint8_t){255},
                  .ack_requested = true},
       .nr_dl_tdoa = true},
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER,
                  .transaction_number = 3,
                  .sequence_number = &(uint8_t){0},
                  .ack_indicator = &(uint8_t){7}}},
  };
  for (size_t i = 0; i < sizeofArray(variants); i++) {
    const lpp_request_capabilities_t *orig = &variants[i];
    // UPER encoded Request Capabilities, as sent by the location server
    LPP_LPP_Message_t enc_pdu = encode_lpp_request_capabilities(orig);
    uint8_t *buf = NULL;
    uint32_t len = 0;
    AssertFatal(lpp_ue_encode_pdu(&enc_pdu, &buf, &len) == 0, "lpp_ue_encode_pdu() failed\n");

    LPP_LPP_Message_t pdu = {0};
    lpp_request_capabilities_t dec = {0};
    AssertFatal(lpp_ue_decode_pdu(&pdu, buf, len) == 0, "lpp_ue_decode_pdu() failed\n");
    AssertFatal(decode_lpp_request_capabilities(&dec, &pdu) == 0, "decode_lpp_request_capabilities() failed\n");
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &pdu);
    AssertFatal(eq_lpp_request_capabilities(orig, &dec),
                "test_lpp_request_capabilities() failed: original and decoded messages do not match\n");
    free_lpp_request_capabilities(&dec);

    // the same message cut short is rejected
    LPP_LPP_Message_t truncated = {0};
    AssertFatal(lpp_ue_decode_pdu(&truncated, buf, 1) < 0, "lpp_ue_decode_pdu() accepted a truncated message\n");
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &truncated);
    free(buf);
  }
  printf("%s() successful\n", __func__);
}

int main(void)
{
  logInit();
  test_lpp_request_capabilities();
  return 0;
}
