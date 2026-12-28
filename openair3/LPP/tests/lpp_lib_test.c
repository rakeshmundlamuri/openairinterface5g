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
#include "lpp_ue_location_information_transfer.h"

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

static lpp_nr_multi_rtt_provide_capabilities_t create_nr_multi_rtt_provide_capabilities(uint16_t band, bool fr2)
{
  lpp_nr_multi_rtt_provide_capabilities_t out = {0};
  fill_prs_capabilities(&out.nr_multi_rtt_prs_capability,
                        &out.nr_dl_prs_qcl_processing_capability,
                        &out.nr_dl_prs_processing_capability,
                        band,
                        fr2);
  lpp_nr_ul_srs_capability_t *srs = &out.nr_ul_srs_capability;
  srs->srs_capability_band_list_length = 1;
  srs->srs_capability_per_band = calloc_or_fail(1, sizeof(*srs->srs_capability_per_band));
  srs->srs_capability_per_band[0].freq_band_indicator_nr = band;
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
// all the OPTIONAL elements of Multi-RTT
static void add_multi_rtt_optional_elements(lpp_nr_multi_rtt_provide_capabilities_t *c)
{
  lpp_nr_multi_rtt_measurement_capability_t *meas = &c->nr_multi_rtt_measurement_capability;
  meas->max_nr_of_rx_tx_meas_fr1 = malloc_or_fail(sizeof(*meas->max_nr_of_rx_tx_meas_fr1));
  *meas->max_nr_of_rx_tx_meas_fr1 = 4;
  meas->max_nr_of_rx_tx_meas_fr2 = malloc_or_fail(sizeof(*meas->max_nr_of_rx_tx_meas_fr2));
  *meas->max_nr_of_rx_tx_meas_fr2 = 1;
  meas->support_of_rsrp_meas_fr1 = true;
  meas->support_of_rsrp_meas_fr2 = true;
  meas->srs_assoc_prs_multi_layers_fr1 = true;
  meas->srs_assoc_prs_multi_layers_fr2 = true;

  lpp_nr_ul_srs_capability_t *srs = &c->nr_ul_srs_capability;
  lpp_srs_capability_per_band_t *sb = &srs->srs_capability_per_band[0];
  sb->olpc_srs_pos = calloc_or_fail(1, sizeof(*sb->olpc_srs_pos));
  sb->olpc_srs_pos->olpc_srs_pos_based_on_prs_serving = true;
  sb->olpc_srs_pos->olpc_srs_pos_based_on_ssb_neigh = true;
  sb->olpc_srs_pos->olpc_srs_pos_based_on_prs_neigh = true;
  sb->olpc_srs_pos->max_number_path_loss_estimate_per_serving = malloc_or_fail(sizeof(unsigned int));
  *sb->olpc_srs_pos->max_number_path_loss_estimate_per_serving = LPP_MAX_NUMBER_PATH_LOSS_ESTIMATE_PER_SERVING_N16;
  sb->spatial_relations_srs_pos = calloc_or_fail(1, sizeof(*sb->spatial_relations_srs_pos));
  *sb->spatial_relations_srs_pos = (lpp_spatial_relations_srs_pos_t){true, true, true, true, true, true};

  srs->srs_pos_resource_config_ca_band_list_length = 1;
  srs->srs_pos_resources_per_band = calloc_or_fail(1, sizeof(*srs->srs_pos_resources_per_band));
  lpp_srs_pos_resources_per_band_t *pr = &srs->srs_pos_resources_per_band[0];
  pr->freq_band_indicator_nr = sb->freq_band_indicator_nr;
  pr->max_number_srs_pos_resource_sets_per_bwp = LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N16;
  pr->max_number_srs_pos_resources_per_bwp = LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N64;
  pr->max_number_periodic_srs_pos_resources_per_bwp = LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N32;
  pr->max_number_ap_srs_pos_resources_per_bwp = malloc_or_fail(sizeof(unsigned int));
  *pr->max_number_ap_srs_pos_resources_per_bwp = LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N8;
  pr->max_number_sp_srs_pos_resources_per_bwp = malloc_or_fail(sizeof(unsigned int));
  *pr->max_number_sp_srs_pos_resources_per_bwp = LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N4;
  srs->max_number_srs_pos_path_loss_estimate_all_serving_cells = malloc_or_fail(sizeof(unsigned int));
  *srs->max_number_srs_pos_path_loss_estimate_all_serving_cells = LPP_MAX_NUMBER_SRS_POS_PATH_LOSS_ESTIMATE_ALL_SERVING_CELLS_N8;
  srs->max_number_srs_pos_spatial_relations_all_serving_cells = malloc_or_fail(sizeof(unsigned int));
  *srs->max_number_srs_pos_spatial_relations_all_serving_cells = LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N0;
  c->additional_paths_report = true;
  c->periodical_reporting = true;
}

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
    lpp_nr_multi_rtt_provide_capabilities_t rtt = create_nr_multi_rtt_provide_capabilities(bands[i].band, bands[i].fr2);
    lpp_nr_multi_rtt_provide_capabilities_t rtt_all = create_nr_multi_rtt_provide_capabilities(bands[i].band, bands[i].fr2);
    add_multi_rtt_optional_elements(&rtt_all);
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
        // Multi-RTT only
        {.header = {.initiator = LPP_INITIATOR_TARGET_DEVICE, .transaction_number = 3, .end_transaction = true},
         .nr_multi_rtt_provide_capabilities = &rtt},
        // Multi-RTT with all the OPTIONAL elements, and DL-TDOA
        {.header = {.initiator = LPP_INITIATOR_TARGET_DEVICE, .transaction_number = 4, .end_transaction = true},
         .nr_dl_tdoa_provide_capabilities = &caps_all,
         .nr_multi_rtt_provide_capabilities = &rtt_all},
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
    free_lpp_nr_multi_rtt_provide_capabilities(&rtt);
    free_lpp_nr_multi_rtt_provide_capabilities(&rtt_all);
  }
  printf("%s() successful\n", __func__);
}

/** @brief Test LPP Request Location Information enc/dec; decoding must fail on a truncated message */
static void test_lpp_request_location_information(void)
{
  const lpp_header_t header = {.initiator = LPP_INITIATOR_LOCATION_SERVER, .transaction_number = 5};
  lpp_common_ies_request_location_information_t common_min = {.location_information_type =
                                                                  LPP_LOCATION_INFORMATION_TYPE_LOCATION_MEASUREMENTS_REQUIRED};
  // the reporting amount has the default value, which is not encoded
  lpp_common_ies_request_location_information_t common_default_amount = {
      .location_information_type = LPP_LOCATION_INFORMATION_TYPE_LOCATION_ESTIMATE_REQUIRED,
      .periodical_reporting = &(lpp_periodical_reporting_criteria_t){.reporting_amount = LPP_REPORTING_AMOUNT_RA_INFINITY,
                                                                     .reporting_interval = LPP_REPORTING_INTERVAL_RI0_25},
      .qos = &(lpp_qos_t){0}};
  lpp_common_ies_request_location_information_t common_all = {
      .location_information_type = LPP_LOCATION_INFORMATION_TYPE_LOCATION_ESTIMATE_PREFERRED,
      .triggered_reporting = &(lpp_triggered_reporting_criteria_t){.cell_change = true, .reporting_duration = 255},
      .periodical_reporting = &(lpp_periodical_reporting_criteria_t){.reporting_amount = LPP_REPORTING_AMOUNT_RA16,
                                                                     .reporting_interval = LPP_REPORTING_INTERVAL_RI64},
      .qos = &(lpp_qos_t){.horizontal_accuracy = &(lpp_horizontal_accuracy_t){.accuracy = 127, .confidence = 100},
                          .vertical_coordinate_request = true,
                          .response_time = &(uint8_t){128},
                          .velocity_request = true},
      .environment = &(lpp_environment_pr){LPP_ENVIRONMENT_MIXED_AREA}};
  lpp_nr_dl_tdoa_request_location_information_t tdoa_min = {0};
  lpp_nr_dl_tdoa_request_location_information_t tdoa_all = {
      .nr_dl_prs_rstd_measurement_info_request = true,
      .prs_rsrp_requested = true,
      .nr_assistance_availability = true,
      .report_config = &(lpp_nr_dl_tdoa_report_config_t){.max_dl_prs_rstd_measurements_per_trp_pair = &(uint8_t){4},
                                                         .timing_reporting_granularity_factor = &(uint8_t){5}},
      .additional_paths_requested = true};
  lpp_nr_dl_tdoa_request_location_information_t tdoa_empty_config = {.report_config = &(lpp_nr_dl_tdoa_report_config_t){0}};
  lpp_nr_dl_tdoa_request_location_information_t tdoa_config_limits = {
      .report_config = &(lpp_nr_dl_tdoa_report_config_t){.max_dl_prs_rstd_measurements_per_trp_pair = &(uint8_t){1},
                                                         .timing_reporting_granularity_factor = &(uint8_t){0}}};
  lpp_nr_multi_rtt_request_location_information_t rtt_min = {0};
  lpp_nr_multi_rtt_request_location_information_t rtt_all = {
      .nr_ue_rx_tx_time_diff_measurement_info_request = true,
      .prs_rsrp_requested = true,
      .nr_assistance_availability = true,
      .report_config = {.max_dl_prs_rx_tx_time_diff_meas_per_trp = &(uint8_t){4},
                        .timing_reporting_granularity_factor = &(uint8_t){5}},
      .additional_paths_requested = true};
  lpp_nr_multi_rtt_request_location_information_t rtt_config_limits = {
      .report_config = {.max_dl_prs_rx_tx_time_diff_meas_per_trp = &(uint8_t){1},
                        .timing_reporting_granularity_factor = &(uint8_t){0}}};
  const lpp_request_location_information_t variants[] = {
      {.header = header},
      {.header = header, .common = &common_min},
      {.header = header, .common = &common_default_amount},
      {.header = header, .nr_dl_tdoa = &tdoa_min},
      {.header = header, .nr_dl_tdoa = &tdoa_empty_config},
      {.header = header, .nr_dl_tdoa = &tdoa_config_limits},
      {.header = header, .nr_multi_rtt = &rtt_min},
      {.header = header, .nr_multi_rtt = &rtt_config_limits},
      {.header = header, .common = &common_min, .nr_dl_tdoa = &tdoa_min, .nr_multi_rtt = &rtt_all},
      {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER,
                  .transaction_number = 255,
                  .sequence_number = &(uint8_t){7},
                  .ack_requested = true},
       .common = &common_all,
       .nr_dl_tdoa = &tdoa_all,
       .nr_multi_rtt = &rtt_all},
  };
  for (size_t i = 0; i < sizeofArray(variants); i++) {
    const lpp_request_location_information_t *orig = &variants[i];
    LPP_LPP_Message_t enc_pdu = encode_lpp_request_location_information(orig);
    uint8_t *buf = NULL;
    uint32_t len = 0;
    AssertFatal(lpp_ue_encode_pdu(&enc_pdu, &buf, &len) == 0, "lpp_ue_encode_pdu() failed\n");

    LPP_LPP_Message_t pdu = {0};
    lpp_request_location_information_t dec = {0};
    AssertFatal(lpp_ue_decode_pdu(&pdu, buf, len) == 0, "lpp_ue_decode_pdu() failed\n");
    AssertFatal(decode_lpp_request_location_information(&dec, &pdu) == 0, "decode_lpp_request_location_information() failed\n");
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &pdu);
    AssertFatal(eq_lpp_request_location_information(orig, &dec),
                "test_lpp_request_location_information() failed: original and decoded messages do not match\n");
    free_lpp_request_location_information(&dec);

    // the same message cut short is rejected
    LPP_LPP_Message_t truncated = {0};
    AssertFatal(lpp_ue_decode_pdu(&truncated, buf, 3) < 0, "lpp_ue_decode_pdu() accepted a truncated message\n");
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &truncated);
    free(buf);
  }
  printf("%s() successful\n", __func__);
}

/** @brief Test LPP Provide Location Information enc/dec; decoding must fail on a truncated message */
static void test_lpp_provide_location_information(void)
{
  const lpp_header_t header = {.initiator = LPP_INITIATOR_TARGET_DEVICE, .transaction_number = 5, .end_transaction = true};
  for (int cause = LPP_NR_DL_TDOA_ERROR_UNDEFINED; cause <= LPP_NR_DL_TDOA_ERROR_LOCATION_CALCULATION_ASSISTANCE_DATA_MISSING;
       cause++) {
    // the causes of the methods have the same number of values, up to the last one of the NR Multi-RTT
    lpp_location_failure_cause_pr failure_cause =
        cause % (LPP_LOCATION_FAILURE_CAUSE_PERIODIC_LOCATION_MEASUREMENTS_NOT_AVAILABLE + 1);
    lpp_nr_dl_tdoa_target_device_error_cause_pr tdoa_cause = cause;
    lpp_nr_multi_rtt_target_device_error_cause_pr rtt_cause = cause;
    lpp_common_ies_provide_location_information_t common = {.location_error = &failure_cause};
    lpp_nr_dl_tdoa_provide_location_information_t tdoa = {.target_device_error_cause = &tdoa_cause};
    lpp_nr_multi_rtt_provide_location_information_t rtt = {.target_device_error_cause = &rtt_cause};
    lpp_common_ies_provide_location_information_t common_empty = {0};
    lpp_nr_dl_tdoa_provide_location_information_t tdoa_empty = {0};
    lpp_nr_multi_rtt_provide_location_information_t rtt_empty = {0};
    // DL-TDOA measurements: the minimum and all the optional elements, with the maximum of the values
    lpp_nr_dl_tdoa_signal_measurement_information_t meas_min = {
        .dl_prs_reference_info = {.dl_prs_id = 0},
        .nr_dl_tdoa_meas_list_length = 1,
        .nr_dl_tdoa_meas_list =
            &(lpp_nr_dl_tdoa_meas_element_t){.dl_prs_id = 1, .nr_time_stamp = {.nr_slot_scs = LPP_NR_SLOT_PR_SCS15}}};
    lpp_ncgi_t ncgi_2_digits = {.plmn = {.mcc = 1, .mnc = 1, .mnc_digit_length = 2}, .nr_cell_identity = 0xe0001};
    lpp_ncgi_t ncgi_3_digits = {.plmn = {.mcc = 999, .mnc = 7, .mnc_digit_length = 3}, .nr_cell_identity = 0xfffffffffULL};
    lpp_nr_dl_tdoa_meas_element_t elements[] = {
        {.dl_prs_id = 255,
         .nr_phys_cell_id = &(uint16_t){1007},
         .nr_cell_global_id = &ncgi_2_digits,
         .nr_arfcn = &(uint32_t){3279165},
         .nr_dl_prs_resource_id = &(uint8_t){63},
         .nr_dl_prs_resource_set_id = &(uint8_t){7},
         .nr_time_stamp = {.dl_prs_id = 255,
                           .nr_phys_cell_id = &(uint16_t){1007},
                           .nr_cell_global_id = &ncgi_3_digits,
                           .nr_arfcn = &(uint32_t){3279165},
                           .nr_sfn = 1023,
                           .nr_slot_scs = LPP_NR_SLOT_PR_SCS120,
                           .nr_slot = 79},
         .nr_rstd = {.k = 5, .value = 61565},
         .nr_additional_path_list_length = 2,
         .nr_additional_path_list =
             (lpp_nr_additional_path_t[]){
                 {.nr_relative_time_difference = {.k = 5, .value = 511},
                  .nr_path_quality = &(lpp_nr_timing_quality_t){.value = 31, .resolution = LPP_NR_TIMING_QUALITY_RESOLUTION_M30}},
                 {.nr_relative_time_difference = {.k = 0, .value = 16351}}},
         .nr_timing_quality = {.value = 31, .resolution = LPP_NR_TIMING_QUALITY_RESOLUTION_M30},
         .nr_dl_prs_rsrp_result = &(uint8_t){126}},
        {.dl_prs_id = 0,
         .nr_time_stamp = {.nr_slot_scs = LPP_NR_SLOT_PR_SCS30, .nr_slot = 19},
         .nr_rstd = {.k = 0, .value = 1970049},
         .nr_timing_quality = {.value = 0, .resolution = LPP_NR_TIMING_QUALITY_RESOLUTION_MDOT1}},
    };
    lpp_nr_dl_tdoa_signal_measurement_information_t meas_all = {
        .dl_prs_reference_info = {.dl_prs_id = 255,
                                  .nr_dl_prs_resource_id_list_length = 2,
                                  .nr_dl_prs_resource_id_list = (uint8_t[]){0, 63},
                                  .nr_dl_prs_resource_set_id = &(uint8_t){7}},
        .nr_dl_tdoa_meas_list_length = sizeofArray(elements),
        .nr_dl_tdoa_meas_list = elements};
    lpp_nr_dl_tdoa_provide_location_information_t tdoa_meas_min = {.signal_measurement_information = &meas_min};
    lpp_nr_dl_tdoa_provide_location_information_t tdoa_meas_all = {.signal_measurement_information = &meas_all,
                                                                   .target_device_error_cause = &tdoa_cause};
    // Multi-RTT measurements: the minimum and all the optional elements, with the maximum of the values
    lpp_nr_multi_rtt_signal_measurement_information_t rtt_meas_min = {
        .nr_multi_rtt_meas_list_length = 1,
        .nr_multi_rtt_meas_list =
            &(lpp_nr_multi_rtt_meas_element_t){.dl_prs_id = 1, .nr_time_stamp = {.nr_slot_scs = LPP_NR_SLOT_PR_SCS15}}};
    lpp_nr_multi_rtt_meas_element_t rtt_elements[] = {
        {.dl_prs_id = 255,
         .nr_phys_cell_id = &(uint16_t){1007},
         .nr_cell_global_id = &ncgi_3_digits,
         .nr_arfcn = &(uint32_t){3279165},
         .nr_dl_prs_resource_id = &(uint8_t){63},
         .nr_dl_prs_resource_set_id = &(uint8_t){7},
         .nr_ue_rx_tx_time_diff = {.k = 5, .value = 61565},
         .nr_additional_path_list_length = 1,
         .nr_additional_path_list = (lpp_nr_additional_path_t[]){{.nr_relative_time_difference = {.k = 3, .value = 2044}}},
         .nr_time_stamp = {.dl_prs_id = 255,
                           .nr_phys_cell_id = &(uint16_t){0},
                           .nr_cell_global_id = &ncgi_2_digits,
                           .nr_arfcn = &(uint32_t){0},
                           .nr_sfn = 1023,
                           .nr_slot_scs = LPP_NR_SLOT_PR_SCS60,
                           .nr_slot = 39},
         .nr_timing_quality = {.value = 31, .resolution = LPP_NR_TIMING_QUALITY_RESOLUTION_M10},
         .nr_dl_prs_rsrp_result = &(uint8_t){126}},
        {.dl_prs_id = 0,
         .nr_time_stamp = {.nr_slot_scs = LPP_NR_SLOT_PR_SCS120, .nr_slot = 79},
         .nr_ue_rx_tx_time_diff = {.k = 0, .value = 1970049},
         .nr_timing_quality = {.value = 0, .resolution = LPP_NR_TIMING_QUALITY_RESOLUTION_MDOT1}},
    };
    lpp_nr_multi_rtt_signal_measurement_information_t rtt_meas_all = {
        .nr_multi_rtt_meas_list_length = sizeofArray(rtt_elements),
        .nr_multi_rtt_meas_list = rtt_elements,
        .nr_nta_offset = &(lpp_nr_nta_offset_pr){LPP_NR_NTA_OFFSET_NTA4}};
    lpp_nr_multi_rtt_provide_location_information_t rtt_with_meas_min = {.signal_measurement_information = &rtt_meas_min};
    lpp_nr_multi_rtt_provide_location_information_t rtt_with_meas_all = {.signal_measurement_information = &rtt_meas_all,
                                                                         .target_device_error_cause = &rtt_cause};
    const lpp_provide_location_information_t variants[] = {
        {.header = header},
        {.header = header, .common = &common},
        {.header = header, .nr_dl_tdoa = &tdoa},
        {.header = header, .nr_multi_rtt = &rtt},
        // with DL-TDOA measurements
        {.header = header, .nr_dl_tdoa = &tdoa_meas_min},
        {.header = header, .nr_dl_tdoa = &tdoa_meas_all, .nr_multi_rtt = &rtt},
        // with Multi-RTT measurements
        {.header = header, .nr_multi_rtt = &rtt_with_meas_min},
        {.header = header, .nr_dl_tdoa = &tdoa_meas_all, .nr_multi_rtt = &rtt_with_meas_all},
        // without errors
        {.header = header, .common = &common_empty, .nr_dl_tdoa = &tdoa_empty, .nr_multi_rtt = &rtt_empty},
        {.header = {.initiator = LPP_INITIATOR_LOCATION_SERVER,
                    .transaction_number = 255,
                    .sequence_number = &(uint8_t){255},
                    .ack_indicator = &(uint8_t){7}},
         .common = &common,
         .nr_dl_tdoa = &tdoa,
         .nr_multi_rtt = &rtt},
    };
    for (size_t i = 0; i < sizeofArray(variants); i++) {
      const lpp_provide_location_information_t *orig = &variants[i];
      LPP_LPP_Message_t enc_pdu = encode_lpp_provide_location_information(orig);
      uint8_t *buf = NULL;
      uint32_t len = 0;
      AssertFatal(lpp_ue_encode_pdu(&enc_pdu, &buf, &len) == 0, "lpp_ue_encode_pdu() failed\n");

      LPP_LPP_Message_t pdu = {0};
      lpp_provide_location_information_t dec = {0};
      AssertFatal(lpp_ue_decode_pdu(&pdu, buf, len) == 0, "lpp_ue_decode_pdu() failed\n");
      AssertFatal(decode_lpp_provide_location_information(&dec, &pdu) == 0, "decode_lpp_provide_location_information() failed\n");
      ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &pdu);
      // a common IEs without location error is not encoded
      lpp_provide_location_information_t expected = *orig;
      if (expected.common && !expected.common->location_error)
        expected.common = NULL;
      AssertFatal(eq_lpp_provide_location_information(&expected, &dec),
                  "test_lpp_provide_location_information() failed: original and decoded messages do not match\n");
      free_lpp_provide_location_information(&dec);

      // the same message cut short is rejected
      LPP_LPP_Message_t truncated = {0};
      AssertFatal(lpp_ue_decode_pdu(&truncated, buf, 3) < 0, "lpp_ue_decode_pdu() accepted a truncated message\n");
      ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_LPP_LPP_Message, &truncated);
      free(buf);
    }
  }
  printf("%s() successful\n", __func__);
}

int main(void)
{
  logInit();
  test_lpp_request_capabilities();
  test_lpp_provide_capabilities();
  test_lpp_request_location_information();
  test_lpp_provide_location_information();
  return 0;
}
