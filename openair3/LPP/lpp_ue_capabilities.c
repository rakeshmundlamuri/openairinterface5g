/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_capabilities.h"
#include "common/utils/assertions.h"
#include "common/utils/utils.h"

#define NR_FR2_FIRST_BAND 257

/**
 * PRS, QCL and processing capabilities of the nrUE: one PRS resource set per TRP and 64 resources per set. The UE measures
 * ToA only: no QCL with SSB or PRS of other cells. The processing limits are deliberately low (12 symbols every 8 ms).
 */
static void fill_prs_capabilities(lpp_nr_dl_prs_resources_capability_t *res,
                                  lpp_nr_dl_prs_qcl_processing_capability_t *qcl,
                                  lpp_nr_dl_prs_processing_capability_t *proc,
                                  uint16_t band,
                                  lpp_max_nr_of_trp_across_freqs_pr max_trp)
{
  const bool fr2 = band >= NR_FR2_FIRST_BAND;
  res->max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer = 1;
  res->max_nr_of_trp_across_freqs = max_trp;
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
  pb->dl_prs_buffer_type = LPP_DL_PRS_BUFFER_TYPE_TYPE2; // the whole slot is buffered
  pb->duration_of_prs_processing.duration_of_prs_processing_symbols = LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N12;
  pb->duration_of_prs_processing.duration_of_prs_processing_symbols_in_every_tms =
      LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N8;
  proc->max_supported_freq_layers = 1;
}

lpp_ue_config_t get_default_lpp_ue_config(void)
{
  return (lpp_ue_config_t){
      .dl_tdoa = {.offered = true, .pos_modes = LPP_POS_MODE_UE_ASSISTED, .max_trp = LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N12}};
}

lpp_nr_dl_tdoa_provide_capabilities_t get_lpp_nr_dl_tdoa_capabilities(const lpp_ue_method_config_t *cfg, uint16_t ue_band)
{
  DevAssert(cfg->offered);
  const uint16_t band = cfg->band ? cfg->band : ue_band;
  lpp_nr_dl_tdoa_provide_capabilities_t c = {.nr_dl_tdoa_mode = cfg->pos_modes};
  fill_prs_capabilities(&c.nr_dl_tdoa_prs_capability,
                        &c.nr_dl_prs_qcl_processing_capability,
                        &c.nr_dl_prs_processing_capability,
                        band,
                        cfg->max_trp);
  c.nr_dl_tdoa_measurement_capability.dl_rstd_measurement_per_pair_of_trp_fr1 = 1;
  c.nr_dl_tdoa_measurement_capability.dl_rstd_measurement_per_pair_of_trp_fr2 = 1;
  return c;
}

lpp_nr_multi_rtt_provide_capabilities_t get_lpp_nr_multi_rtt_capabilities(const lpp_ue_method_config_t *cfg, uint16_t ue_band)
{
  DevAssert(cfg->offered);
  const uint16_t band = cfg->band ? cfg->band : ue_band;
  lpp_nr_multi_rtt_provide_capabilities_t c = {0};
  fill_prs_capabilities(&c.nr_multi_rtt_prs_capability,
                        &c.nr_dl_prs_qcl_processing_capability,
                        &c.nr_dl_prs_processing_capability,
                        band,
                        cfg->max_trp);
  lpp_nr_multi_rtt_measurement_capability_t *meas = &c.nr_multi_rtt_measurement_capability;
  meas->max_nr_of_rx_tx_meas_fr1 = malloc_or_fail(sizeof(*meas->max_nr_of_rx_tx_meas_fr1));
  *meas->max_nr_of_rx_tx_meas_fr1 = 1;
  meas->max_nr_of_rx_tx_meas_fr2 = malloc_or_fail(sizeof(*meas->max_nr_of_rx_tx_meas_fr2));
  *meas->max_nr_of_rx_tx_meas_fr2 = 1;
  lpp_nr_ul_srs_capability_t *srs = &c.nr_ul_srs_capability;
  srs->srs_capability_band_list_length = 1;
  srs->srs_capability_per_band = calloc_or_fail(1, sizeof(*srs->srs_capability_per_band));
  srs->srs_capability_per_band[0].freq_band_indicator_nr = band;
  return c;
}
