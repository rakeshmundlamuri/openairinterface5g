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

// PRS, QCL and processing capabilities
static void fill_prs_capabilities(lpp_nr_dl_prs_resources_capability_t *res,
                                  lpp_nr_dl_prs_qcl_processing_capability_t *qcl,
                                  lpp_nr_dl_prs_processing_capability_t *proc,
                                  uint16_t band,
                                  bool fr2)
{
  res->max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer = 1;
  res->max_nr_of_trp_across_freqs = LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N12;
  res->max_nr_of_pos_layer = 1;
  res->dl_prs_resources_capability_band_list_length = 1;
  res->dl_prs_resources_capability_per_band = calloc_or_fail(1, sizeof(*res->dl_prs_resources_capability_per_band));
  res->dl_prs_resources_capability_per_band[0] = (lpp_dl_prs_resources_capability_per_band_t){
      .freq_band_indicator_nr = band,
      .max_nr_of_dl_prs_resources_per_resource_set = LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N64,
      .max_nr_of_dl_prs_resources_per_positioning_frequencylayer =
          LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N512};
  res->dl_prs_resources_band_combination_list_length = 1;
  res->dl_prs_resources_band_combination = calloc_or_fail(1, sizeof(*res->dl_prs_resources_band_combination));
  lpp_dl_prs_resources_band_combination_t *comb = &res->dl_prs_resources_band_combination[0];
  comb->band_list_length = 1;
  comb->freq_band_indicator_nr = calloc_or_fail(1, sizeof(*comb->freq_band_indicator_nr));
  comb->freq_band_indicator_nr[0] = band;
  lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t *all =
      &comb->max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
  if (fr2) {
    all->present = LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR2_ONLY;
    all->choice.fr2_only = LPP_FR2_ONLY_N64;
  } else {
    all->present = LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_ONLY;
    all->choice.fr1_only = LPP_FR1_ONLY_N64;
  }

  qcl->dl_prs_qcl_processing_capability_band_list_length = 1;
  qcl->dl_prs_qcl_processing_capability_per_band = calloc_or_fail(1, sizeof(*qcl->dl_prs_qcl_processing_capability_per_band));
  qcl->dl_prs_qcl_processing_capability_per_band[0].freq_band_indicator_nr = band;

  proc->prs_processing_capability_band_list_length = 1;
  proc->prs_processing_capability_per_band = calloc_or_fail(1, sizeof(*proc->prs_processing_capability_per_band));
  lpp_prs_processing_capability_per_band_t *pb = &proc->prs_processing_capability_per_band[0];
  pb->freq_band_indicator_nr = band;
  if (fr2) {
    pb->supported_bandwidth_prs.present = LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR2;
    pb->supported_bandwidth_prs.choice.fr2 = LPP_SUPPORTED_BANDWIDTH_PRS_FR2_MHZ100;
  } else {
    pb->supported_bandwidth_prs.present = LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR1;
    pb->supported_bandwidth_prs.choice.fr1 = LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ100;
  }
  pb->dl_prs_buffer_type = LPP_DL_PRS_BUFFER_TYPE_TYPE2;
  lpp_duration_of_prs_processing_t *dur = &pb->duration_of_prs_processing;
  dur->duration_of_prs_processing_symbols = LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N12;
  dur->duration_of_prs_processing_symbols_in_every_tms = LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N8;
  proc->max_supported_freq_layers = 1;
}

static lpp_nr_dl_tdoa_provide_capabilities_t create_nr_dl_tdoa_provide_capabilities(uint16_t band, bool fr2)
{
  lpp_nr_dl_tdoa_provide_capabilities_t out = {0};
  lpp_nr_dl_tdoa_provide_capabilities_t *c = &out;
  c->nr_dl_tdoa_mode = LPP_POS_MODE_UE_ASSISTED;
  fill_prs_capabilities(&c->nr_dl_tdoa_prs_capability,
                        &c->nr_dl_prs_qcl_processing_capability,
                        &c->nr_dl_prs_processing_capability,
                        band,
                        fr2);
  lpp_nr_dl_tdoa_measurement_capability_t *meas = &c->nr_dl_tdoa_measurement_capability;
  meas->dl_rstd_measurement_per_pair_of_trp_fr1 = 1;
  meas->dl_rstd_measurement_per_pair_of_trp_fr2 = 1;
  return out;
}

/** @brief Add all the OPTIONAL elements to NR DL-TDOA capabilities of create_nr_dl_tdoa_provide_capabilities() */
static void add_nr_dl_tdoa_optional_elements(lpp_nr_dl_tdoa_provide_capabilities_t *c)
{
  lpp_nr_dl_tdoa_measurement_capability_t *meas = &c->nr_dl_tdoa_measurement_capability;
  meas->support_of_dl_prs_rsrp_meas_fr1 = true;
  meas->support_of_dl_prs_rsrp_meas_fr2 = true;
  lpp_dl_prs_qcl_processing_capability_per_band_t *qcl_band =
      &c->nr_dl_prs_qcl_processing_capability.dl_prs_qcl_processing_capability_per_band[0];
  qcl_band->ssb_from_neigh_cell_as_qcl = true;
  qcl_band->prs_from_serv_neigh_cell_as_qcl = true;
  lpp_nr_dl_prs_processing_capability_t *proc = &c->nr_dl_prs_processing_capability;
  proc->simul_lte_nr_prs = true;
  lpp_max_num_of_dl_prs_res_processed_per_slot_t *slot =
      &proc->prs_processing_capability_per_band[0].max_num_of_dl_prs_res_processed_per_slot;
  slot->scs15 = calloc_or_fail(1, sizeof(*slot->scs15));
  *slot->scs15 = LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N1;
  slot->scs30 = calloc_or_fail(1, sizeof(*slot->scs30));
  *slot->scs30 = LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N24;
  slot->scs60 = calloc_or_fail(1, sizeof(*slot->scs60));
  *slot->scs60 = LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N64;
  slot->scs120 = calloc_or_fail(1, sizeof(*slot->scs120));
  *slot->scs120 = LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N8;
  c->additional_paths_report = true;
  c->periodical_reporting = calloc_or_fail(1, sizeof(*c->periodical_reporting));
  *c->periodical_reporting = LPP_POS_MODE_UE_BASED | LPP_POS_MODE_UE_ASSISTED;
  // a second band combination, with the mix of FR1 and FR2
  lpp_nr_dl_prs_resources_capability_t *res = &c->nr_dl_tdoa_prs_capability;
  res->dl_prs_resources_band_combination =
      realloc(res->dl_prs_resources_band_combination, 2 * sizeof(*res->dl_prs_resources_band_combination));
  AssertFatal(res->dl_prs_resources_band_combination != NULL, "out of memory\n");
  lpp_dl_prs_resources_band_combination_t *comb = &res->dl_prs_resources_band_combination[1];
  *comb = (lpp_dl_prs_resources_band_combination_t){.band_list_length = 2};
  comb->freq_band_indicator_nr = calloc_or_fail(2, sizeof(*comb->freq_band_indicator_nr));
  comb->freq_band_indicator_nr[0] = 78;
  comb->freq_band_indicator_nr[1] = 261;
  lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t *all =
      &comb->max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
  all->present = LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_FR2_MIX;
  all->choice.fr1_fr2_mix.fr1 = LPP_FR1_OF_FR1_FR2_MIX_N96;
  all->choice.fr1_fr2_mix.fr2 = LPP_FR2_ONLY_N192;
  res->dl_prs_resources_band_combination_list_length = 2;
}

/** @brief Test LPP Provide Capabilities enc/dec, FR1 and FR2; decoding must fail on a truncated message */
static void test_lpp_provide_capabilities(void)
{
  const struct {
    uint16_t band;
    bool fr2;
  } bands[] = {{78, false}, {261, true}};
  for (size_t i = 0; i < sizeofArray(bands); i++) {
    lpp_nr_dl_tdoa_provide_capabilities_t caps = create_nr_dl_tdoa_provide_capabilities(bands[i].band, bands[i].fr2);
    lpp_nr_dl_tdoa_provide_capabilities_t caps_all = create_nr_dl_tdoa_provide_capabilities(bands[i].band, bands[i].fr2);
    add_nr_dl_tdoa_optional_elements(&caps_all);
    lpp_provide_capabilities_t variants[] = {
        {.header = {.initiator = LPP_INITIATOR_TARGET_DEVICE, .transaction_number = 9, .end_transaction = true},
         .nr_dl_tdoa_provide_capabilities = &caps},
        // with all the OPTIONAL elements
        {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER,
                    .transaction_number = 255,
                    .end_transaction = true,
                    .sequence_number = &(uint8_t){7},
                    .ack_indicator = &(uint8_t){1}},
         .nr_dl_tdoa_provide_capabilities = &caps_all},
        // without capabilities
        {.header = {.initiator = LPP_INITIATOR_TARGET_DEVICE, .transaction_number = 0}},
    };
    for (size_t k = 0; k < sizeofArray(variants); k++) {
      const lpp_provide_capabilities_t *orig = &variants[k];
      LPP_LPP_Message_t enc_pdu = encode_lpp_provide_capabilities(orig);
      uint8_t *buf = NULL;
      uint32_t len = 0;
      AssertFatal(lpp_ue_encode_pdu(&enc_pdu, &buf, &len) == 0, "lpp_ue_encode_pdu() failed\n");

      LPP_LPP_Message_t pdu = {0};
      lpp_provide_capabilities_t dec = {0};
      AssertFatal(lpp_ue_decode_pdu(&pdu, buf, len) == 0, "lpp_ue_decode_pdu() failed\n");
      AssertFatal(decode_lpp_provide_capabilities(&dec, &pdu) == 0, "decode_lpp_provide_capabilities() failed\n");
      ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &pdu);
      AssertFatal(eq_lpp_provide_capabilities(orig, &dec),
                  "test_lpp_provide_capabilities() failed: original and decoded messages do not match\n");
      free_lpp_provide_capabilities(&dec);

      // the same message cut short is rejected
      LPP_LPP_Message_t truncated = {0};
      AssertFatal(lpp_ue_decode_pdu(&truncated, buf, 3) < 0, "lpp_ue_decode_pdu() accepted a truncated message\n");
      ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &truncated);
      free(buf);
    }
    free_lpp_nr_dl_tdoa_provide_capabilities(&caps);
    free_lpp_nr_dl_tdoa_provide_capabilities(&caps_all);
  }
  printf("%s() successful\n", __func__);
}

int main(void)
{
  logInit();
  test_lpp_request_capabilities();
  test_lpp_provide_capabilities();
  return 0;
}
