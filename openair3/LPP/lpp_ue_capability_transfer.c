/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_capability_transfer.h"
#include <string.h>
#include "common/utils/assertions.h"
#include "common/utils/oai_asn1.h"
#include "common/utils/utils.h"
#include "lpp_ue_encoder.h"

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

  uint8_t sequence_number = info->sequence_number++;
  lpp_provide_capabilities_t provide = {.header = {.initiator = req.header.initiator,
                                                   .transaction_number = req.header.transaction_number,
                                                   .end_transaction = true,
                                                   .sequence_number = &sequence_number,
                                                   .ack_indicator = req.header.ack_requested ? req.header.sequence_number : NULL}};

  // Only NR DL-TDOA and NR Multi-RTT methods are supported
  if (req.nr_dl_tdoa)
    provide.nr_dl_tdoa_provide_capabilities = info->dl_tdoa;
  if (req.nr_multi_rtt)
    provide.nr_multi_rtt_provide_capabilities = info->multi_rtt;
  LPP_LPP_Message_t response = encode_lpp_provide_capabilities(&provide);
  free_lpp_request_capabilities(&req);

  uint8_t *buf = NULL;
  uint32_t len = 0;
  if (lpp_ue_encode_pdu(&response, &buf, &len) < 0) {
    LOG_E(NAS, "Cannot encode LPP Provide Capabilities\n");
    return -1;
  }
  info->response = (byte_array_t){.buf = buf, .len = len};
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

static LPP_PositioningModes_t encode_pos_modes(uint8_t modes)
{
  LPP_PositioningModes_t out = {0};
  // posModes bits: standalone (0), ue-based (1), ue-assisted (2)
  out.posModes.buf = calloc_or_fail(1, 1);
  out.posModes.buf[0] = ((modes & LPP_POS_MODE_STANDALONE) ? 0x80 : 0) | ((modes & LPP_POS_MODE_UE_BASED) ? 0x40 : 0)
                        | ((modes & LPP_POS_MODE_UE_ASSISTED) ? 0x20 : 0);
  out.posModes.size = 1;
  out.posModes.bits_unused = 5;
  return out;
}

static LPP_NR_DL_PRS_ResourcesCapability_r16_t encode_nr_dl_prs_resources_capability(const lpp_nr_dl_prs_resources_capability_t *in)
{
  LPP_NR_DL_PRS_ResourcesCapability_r16_t out = {0};
  out.maxNrOfDL_PRS_ResourceSetPerTrpPerFrequencyLayer_r16 = in->max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer;
  out.maxNrOfTRP_AcrossFreqs_r16 = in->max_nr_of_trp_across_freqs;
  out.maxNrOfPosLayer_r16 = in->max_nr_of_pos_layer;
  for (int i = 0; i < in->dl_prs_resources_capability_band_list_length; i++) {
    const lpp_dl_prs_resources_capability_per_band_t *b = &in->dl_prs_resources_capability_per_band[i];
    asn1cSequenceAdd(out.dl_PRS_ResourcesCapabilityBandList_r16.list, LPP_DL_PRS_ResourcesCapabilityPerBand_r16_t, band);
    band->freqBandIndicatorNR_r16 = b->freq_band_indicator_nr;
    band->maxNrOfDL_PRS_ResourcesPerResourceSet_r16 = b->max_nr_of_dl_prs_resources_per_resource_set;
    band->maxNrOfDL_PRS_ResourcesPerPositioningFrequencylayer_r16 = b->max_nr_of_dl_prs_resources_per_positioning_frequencylayer;
  }
  for (int i = 0; i < in->dl_prs_resources_band_combination_list_length; i++) {
    const lpp_dl_prs_resources_band_combination_t *c = &in->dl_prs_resources_band_combination[i];
    asn1cSequenceAdd(out.dl_PRS_ResourcesBandCombinationList_r16.list, LPP_DL_PRS_ResourcesBandCombination_r16_t, comb);
    for (int k = 0; k < c->band_list_length; k++) {
      asn1cSequenceAdd(comb->bandList_r16.list, LPP_FreqBandIndicatorNR_r16_t, band);
      *band = c->freq_band_indicator_nr[k];
    }
    struct LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16 *all =
        &comb->maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16;
    const lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t *in_all =
        &c->max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
    switch (in_all->present) {
      case LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_ONLY:
        all->present =
            LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16_PR_fr1_Only_r16;
        all->choice.fr1_Only_r16 = in_all->choice.fr1_only;
        break;
      case LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR2_ONLY:
        all->present =
            LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16_PR_fr2_Only_r16;
        all->choice.fr2_Only_r16 = in_all->choice.fr2_only;
        break;
      case LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_FR2_MIX:
        all->present =
            LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16_PR_fr1_FR2Mix_r16;
        all->choice.fr1_FR2Mix_r16 = calloc_or_fail(1, sizeof(*all->choice.fr1_FR2Mix_r16));
        all->choice.fr1_FR2Mix_r16->fr1_r16 = in_all->choice.fr1_fr2_mix.fr1;
        all->choice.fr1_FR2Mix_r16->fr2_r16 = in_all->choice.fr1_fr2_mix.fr2;
        break;
      default:
        AssertFatal(false, "LPP: no maxNrOfDL-PRS-ResourcesAcrossAllFL-TRP-ResourceSet\n");
    }
  }
  return out;
}

static LPP_NR_DL_TDOA_MeasurementCapability_r16_t encode_nr_dl_tdoa_measurement_capability(
    const lpp_nr_dl_tdoa_measurement_capability_t *in)
{
  LPP_NR_DL_TDOA_MeasurementCapability_r16_t out = {0};
  out.dl_RSTD_MeasurementPerPairOfTRP_FR1_r16 = in->dl_rstd_measurement_per_pair_of_trp_fr1;
  out.dl_RSTD_MeasurementPerPairOfTRP_FR2_r16 = in->dl_rstd_measurement_per_pair_of_trp_fr2;
  if (in->support_of_dl_prs_rsrp_meas_fr1)
    asn1cCallocOne(out.supportOfDL_PRS_RSRP_MeasFR1_r16, 0);
  if (in->support_of_dl_prs_rsrp_meas_fr2)
    asn1cCallocOne(out.supportOfDL_PRS_RSRP_MeasFR2_r16, 0);
  return out;
}

static LPP_NR_DL_PRS_QCL_ProcessingCapability_r16_t encode_nr_dl_prs_qcl_processing_capability(
    const lpp_nr_dl_prs_qcl_processing_capability_t *in)
{
  LPP_NR_DL_PRS_QCL_ProcessingCapability_r16_t out = {0};
  for (int i = 0; i < in->dl_prs_qcl_processing_capability_band_list_length; i++) {
    const lpp_dl_prs_qcl_processing_capability_per_band_t *b = &in->dl_prs_qcl_processing_capability_per_band[i];
    asn1cSequenceAdd(out.dl_PRS_QCL_ProcessingCapabilityBandList_r16.list, LPP_DL_PRS_QCL_ProcessingCapabilityPerBand_r16_t, band);
    band->freqBandIndicatorNR_r16 = b->freq_band_indicator_nr;
    if (b->ssb_from_neigh_cell_as_qcl)
      asn1cCallocOne(band->ssb_FromNeighCellAsQCL_r16, 0);
    if (b->prs_from_serv_neigh_cell_as_qcl)
      asn1cCallocOne(band->prs_FromServNeighCellAsQCL_r16, 0);
  }
  return out;
}

static LPP_NR_DL_PRS_ProcessingCapability_r16_t encode_nr_dl_prs_processing_capability(
    const lpp_nr_dl_prs_processing_capability_t *in)
{
  LPP_NR_DL_PRS_ProcessingCapability_r16_t out = {0};
  for (int i = 0; i < in->prs_processing_capability_band_list_length; i++) {
    const lpp_prs_processing_capability_per_band_t *b = &in->prs_processing_capability_per_band[i];
    asn1cSequenceAdd(out.prs_ProcessingCapabilityBandList_r16.list, LPP_PRS_ProcessingCapabilityPerBand_r16_t, band);
    band->freqBandIndicatorNR_r16 = b->freq_band_indicator_nr;
    const lpp_supported_bandwidth_prs_t *bw = &b->supported_bandwidth_prs;
    if (bw->present == LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR2) {
      band->supportedBandwidthPRS_r16.present = LPP_PRS_ProcessingCapabilityPerBand_r16__supportedBandwidthPRS_r16_PR_fr2;
      band->supportedBandwidthPRS_r16.choice.fr2 = bw->choice.fr2;
    } else {
      AssertFatal(bw->present == LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR1, "LPP: no supportedBandwidthPRS\n");
      band->supportedBandwidthPRS_r16.present = LPP_PRS_ProcessingCapabilityPerBand_r16__supportedBandwidthPRS_r16_PR_fr1;
      band->supportedBandwidthPRS_r16.choice.fr1 = bw->choice.fr1;
    }
    band->dl_PRS_BufferType_r16 = b->dl_prs_buffer_type;
    const lpp_duration_of_prs_processing_t *dur = &b->duration_of_prs_processing;
    band->durationOfPRS_Processing_r16.durationOfPRS_ProcessingSymbols_r16 = dur->duration_of_prs_processing_symbols;
    band->durationOfPRS_Processing_r16.durationOfPRS_ProcessingSymbolsInEveryTms_r16 =
        dur->duration_of_prs_processing_symbols_in_every_tms;
    const lpp_max_num_of_dl_prs_res_processed_per_slot_t *slot = &b->max_num_of_dl_prs_res_processed_per_slot;
    struct LPP_PRS_ProcessingCapabilityPerBand_r16__maxNumOfDL_PRS_ResProcessedPerSlot_r16 *out_slot =
        &band->maxNumOfDL_PRS_ResProcessedPerSlot_r16;
    if (slot->scs15)
      asn1cCallocOne(out_slot->scs15_r16, *slot->scs15);
    if (slot->scs30)
      asn1cCallocOne(out_slot->scs30_r16, *slot->scs30);
    if (slot->scs60)
      asn1cCallocOne(out_slot->scs60_r16, *slot->scs60);
    if (slot->scs120)
      asn1cCallocOne(out_slot->scs120_r16, *slot->scs120);
  }
  out.maxSupportedFreqLayers_r16 = in->max_supported_freq_layers;
  if (in->simul_lte_nr_prs)
    asn1cCallocOne(out.simulLTE_NR_PRS_r16, 0);
  return out;
}

static LPP_NR_DL_TDOA_ProvideCapabilities_r16_t encode_nr_dl_tdoa_provide_capabilities(
    const lpp_nr_dl_tdoa_provide_capabilities_t *in)
{
  LPP_NR_DL_TDOA_ProvideCapabilities_r16_t out = {0};
  out.nr_DL_TDOA_Mode_r16 = encode_pos_modes(in->nr_dl_tdoa_mode);
  out.nr_DL_TDOA_PRS_Capability_r16 = encode_nr_dl_prs_resources_capability(&in->nr_dl_tdoa_prs_capability);
  out.nr_DL_TDOA_MeasurementCapability_r16 = encode_nr_dl_tdoa_measurement_capability(&in->nr_dl_tdoa_measurement_capability);
  out.nr_DL_PRS_QCL_ProcessingCapability_r16 = encode_nr_dl_prs_qcl_processing_capability(&in->nr_dl_prs_qcl_processing_capability);
  out.nr_DL_PRS_ProcessingCapability_r16 = encode_nr_dl_prs_processing_capability(&in->nr_dl_prs_processing_capability);
  if (in->additional_paths_report)
    asn1cCallocOne(out.additionalPathsReport_r16, 0);
  if (in->periodical_reporting) {
    out.periodicalReporting_r16 = calloc_or_fail(1, sizeof(*out.periodicalReporting_r16));
    *out.periodicalReporting_r16 = encode_pos_modes(*in->periodical_reporting);
  }
  return out;
}

static LPP_NR_Multi_RTT_MeasurementCapability_r16_t encode_nr_multi_rtt_measurement_capability(
    const lpp_nr_multi_rtt_measurement_capability_t *in)
{
  LPP_NR_Multi_RTT_MeasurementCapability_r16_t out = {0};
  if (in->max_nr_of_rx_tx_meas_fr1)
    asn1cCallocOne(out.maxNrOfRx_TX_MeasFR1_r16, *in->max_nr_of_rx_tx_meas_fr1);
  if (in->max_nr_of_rx_tx_meas_fr2)
    asn1cCallocOne(out.maxNrOfRx_TX_MeasFR2_r16, *in->max_nr_of_rx_tx_meas_fr2);
  if (in->support_of_rsrp_meas_fr1)
    asn1cCallocOne(out.supportOfRSRP_MeasFR1_r16, 0);
  if (in->support_of_rsrp_meas_fr2)
    asn1cCallocOne(out.supportOfRSRP_MeasFR2_r16, 0);
  if (in->srs_assoc_prs_multi_layers_fr1)
    asn1cCallocOne(out.srs_AssocPRS_MultiLayersFR1_r16, 0);
  if (in->srs_assoc_prs_multi_layers_fr2)
    asn1cCallocOne(out.srs_AssocPRS_MultiLayersFR2_r16, 0);
  return out;
}

static LPP_NR_UL_SRS_Capability_r16_t encode_nr_ul_srs_capability(const lpp_nr_ul_srs_capability_t *in)
{
  LPP_NR_UL_SRS_Capability_r16_t out = {0};
  for (int i = 0; i < in->srs_capability_band_list_length; i++) {
    const lpp_srs_capability_per_band_t *b = &in->srs_capability_per_band[i];
    asn1cSequenceAdd(out.srs_CapabilityBandList_r16.list, LPP_SRS_CapabilityPerBand_r16_t, band);
    band->freqBandIndicatorNR_r16 = b->freq_band_indicator_nr;
    if (b->olpc_srs_pos) {
      const lpp_olpc_srs_pos_t *o = b->olpc_srs_pos;
      asn1cCalloc(band->olpc_SRS_Pos_r16, olpc);
      if (o->olpc_srs_pos_based_on_prs_serving)
        asn1cCallocOne(olpc->olpc_SRS_PosBasedOnPRS_Serving_r16, 0);
      if (o->olpc_srs_pos_based_on_ssb_neigh)
        asn1cCallocOne(olpc->olpc_SRS_PosBasedOnSSB_Neigh_r16, 0);
      if (o->olpc_srs_pos_based_on_prs_neigh)
        asn1cCallocOne(olpc->olpc_SRS_PosBasedOnPRS_Neigh_r16, 0);
      if (o->max_number_path_loss_estimate_per_serving)
        asn1cCallocOne(olpc->maxNumberPathLossEstimatePerServing_r16, *o->max_number_path_loss_estimate_per_serving);
    }
    if (b->spatial_relations_srs_pos) {
      const lpp_spatial_relations_srs_pos_t *r = b->spatial_relations_srs_pos;
      asn1cCalloc(band->spatialRelationsSRS_Pos_r16, rel);
      if (r->spatial_relation_srs_pos_based_on_ssb_serving)
        asn1cCallocOne(rel->spatialRelation_SRS_PosBasedOnSSB_Serving_r16, 0);
      if (r->spatial_relation_srs_pos_based_on_csi_rs_serving)
        asn1cCallocOne(rel->spatialRelation_SRS_PosBasedOnCSI_RS_Serving_r16, 0);
      if (r->spatial_relation_srs_pos_based_on_prs_serving)
        asn1cCallocOne(rel->spatialRelation_SRS_PosBasedOnPRS_Serving_r16, 0);
      if (r->spatial_relation_srs_pos_based_on_srs)
        asn1cCallocOne(rel->spatialRelation_SRS_PosBasedOnSRS_r16, 0);
      if (r->spatial_relation_srs_pos_based_on_ssb_neigh)
        asn1cCallocOne(rel->spatialRelation_SRS_PosBasedOnSSB_Neigh_r16, 0);
      if (r->spatial_relation_srs_pos_based_on_prs_neigh)
        asn1cCallocOne(rel->spatialRelation_SRS_PosBasedOnPRS_Neigh_r16, 0);
    }
  }
  if (in->srs_pos_resource_config_ca_band_list_length > 0) {
    asn1cCalloc(out.srs_PosResourceConfigCA_BandList_r16, ca_list);
    for (int i = 0; i < in->srs_pos_resource_config_ca_band_list_length; i++) {
      const lpp_srs_pos_resources_per_band_t *b = &in->srs_pos_resources_per_band[i];
      asn1cSequenceAdd(ca_list->list, LPP_SRS_PosResourcesPerBand_r16_t, band);
      band->freqBandIndicatorNR_r16 = b->freq_band_indicator_nr;
      band->maxNumberSRS_PosResourceSetsPerBWP_r16 = b->max_number_srs_pos_resource_sets_per_bwp;
      band->maxNumberSRS_PosResourcesPerBWP_r16 = b->max_number_srs_pos_resources_per_bwp;
      band->maxNumberPeriodicSRS_PosResourcesPerBWP_r16 = b->max_number_periodic_srs_pos_resources_per_bwp;
      if (b->max_number_ap_srs_pos_resources_per_bwp)
        asn1cCallocOne(band->maxNumberAP_SRS_PosResourcesPerBWP_r16, *b->max_number_ap_srs_pos_resources_per_bwp);
      if (b->max_number_sp_srs_pos_resources_per_bwp)
        asn1cCallocOne(band->maxNumberSP_SRS_PosResourcesPerBWP_r16, *b->max_number_sp_srs_pos_resources_per_bwp);
    }
  }
  if (in->max_number_srs_pos_path_loss_estimate_all_serving_cells)
    asn1cCallocOne(out.maxNumberSRS_PosPathLossEstimateAllServingCells_r16,
                   *in->max_number_srs_pos_path_loss_estimate_all_serving_cells);
  if (in->max_number_srs_pos_spatial_relations_all_serving_cells)
    asn1cCallocOne(out.maxNumberSRS_PosSpatialRelationsAllServingCells_r16,
                   *in->max_number_srs_pos_spatial_relations_all_serving_cells);
  return out;
}

static LPP_NR_Multi_RTT_ProvideCapabilities_r16_t encode_nr_multi_rtt_provide_capabilities(
    const lpp_nr_multi_rtt_provide_capabilities_t *in)
{
  LPP_NR_Multi_RTT_ProvideCapabilities_r16_t out = {0};
  out.nr_Multi_RTT_PRS_Capability_r16 = encode_nr_dl_prs_resources_capability(&in->nr_multi_rtt_prs_capability);
  out.nr_Multi_RTT_MeasurementCapability_r16 = encode_nr_multi_rtt_measurement_capability(&in->nr_multi_rtt_measurement_capability);
  out.nr_DL_PRS_QCL_ProcessingCapability_r16 = encode_nr_dl_prs_qcl_processing_capability(&in->nr_dl_prs_qcl_processing_capability);
  out.nr_DL_PRS_ProcessingCapability_r16 = encode_nr_dl_prs_processing_capability(&in->nr_dl_prs_processing_capability);
  out.nr_UL_SRS_Capability_r16 = encode_nr_ul_srs_capability(&in->nr_ul_srs_capability);
  if (in->additional_paths_report)
    asn1cCallocOne(out.additionalPathsReport_r16, 0);
  if (in->periodical_reporting)
    asn1cCallocOne(out.periodicalReporting_r16, 0);
  return out;
}

// the extension holding the NR methods is only present with at least one method
static struct LPP_ProvideCapabilities_r9_IEs__ext2 *get_ext2(LPP_ProvideCapabilities_r9_IEs_t *ies)
{
  if (ies->ext2 == NULL)
    ies->ext2 = calloc_or_fail(1, sizeof(*ies->ext2));
  return ies->ext2;
}

LPP_LPP_Message_t encode_lpp_provide_capabilities(const lpp_provide_capabilities_t *in)
{
  LPP_LPP_Message_t out = encode_lpp_header(&in->header, LPP_LPP_MessageBody__c1_PR_provideCapabilities);
  struct LPP_LPP_MessageBody__c1 *c1 = out.lpp_MessageBody->choice.c1;
  asn1cCalloc(c1->choice.provideCapabilities, provide);
  provide->criticalExtensions.present = LPP_ProvideCapabilities__criticalExtensions_PR_c1;
  asn1cCalloc(provide->criticalExtensions.choice.c1, crit);
  crit->present = LPP_ProvideCapabilities__criticalExtensions__c1_PR_provideCapabilities_r9;
  asn1cCalloc(crit->choice.provideCapabilities_r9, ies);
  // Only the NR DL-TDOA and NR Multi-RTT method OPTIONAL elements are supported
  if (in->nr_dl_tdoa_provide_capabilities) {
    struct LPP_ProvideCapabilities_r9_IEs__ext2 *ext2 = get_ext2(ies);
    ext2->nr_DL_TDOA_ProvideCapabilities_r16 = calloc_or_fail(1, sizeof(*ext2->nr_DL_TDOA_ProvideCapabilities_r16));
    *ext2->nr_DL_TDOA_ProvideCapabilities_r16 = encode_nr_dl_tdoa_provide_capabilities(in->nr_dl_tdoa_provide_capabilities);
  }
  if (in->nr_multi_rtt_provide_capabilities) {
    struct LPP_ProvideCapabilities_r9_IEs__ext2 *ext2 = get_ext2(ies);
    ext2->nr_Multi_RTT_ProvideCapabilities_r16 = calloc_or_fail(1, sizeof(*ext2->nr_Multi_RTT_ProvideCapabilities_r16));
    *ext2->nr_Multi_RTT_ProvideCapabilities_r16 = encode_nr_multi_rtt_provide_capabilities(in->nr_multi_rtt_provide_capabilities);
  }
  return out;
}

static void free_nr_dl_prs_resources_capability(lpp_nr_dl_prs_resources_capability_t *res)
{
  free(res->dl_prs_resources_capability_per_band);
  for (int i = 0; i < res->dl_prs_resources_band_combination_list_length; i++)
    free(res->dl_prs_resources_band_combination[i].freq_band_indicator_nr);
  free(res->dl_prs_resources_band_combination);
}

static void free_nr_dl_prs_processing_capability(lpp_nr_dl_prs_processing_capability_t *proc)
{
  for (int i = 0; i < proc->prs_processing_capability_band_list_length; i++) {
    lpp_max_num_of_dl_prs_res_processed_per_slot_t *slot =
        &proc->prs_processing_capability_per_band[i].max_num_of_dl_prs_res_processed_per_slot;
    free(slot->scs15);
    free(slot->scs30);
    free(slot->scs60);
    free(slot->scs120);
  }
  free(proc->prs_processing_capability_per_band);
}

void free_lpp_nr_dl_tdoa_provide_capabilities(lpp_nr_dl_tdoa_provide_capabilities_t *c)
{
  DevAssert(c != NULL);
  free_nr_dl_prs_resources_capability(&c->nr_dl_tdoa_prs_capability);
  free(c->nr_dl_prs_qcl_processing_capability.dl_prs_qcl_processing_capability_per_band);
  free_nr_dl_prs_processing_capability(&c->nr_dl_prs_processing_capability);
  free(c->periodical_reporting);
}

void free_lpp_nr_multi_rtt_provide_capabilities(lpp_nr_multi_rtt_provide_capabilities_t *c)
{
  DevAssert(c != NULL);
  free_nr_dl_prs_resources_capability(&c->nr_multi_rtt_prs_capability);
  free(c->nr_multi_rtt_measurement_capability.max_nr_of_rx_tx_meas_fr1);
  free(c->nr_multi_rtt_measurement_capability.max_nr_of_rx_tx_meas_fr2);
  free(c->nr_dl_prs_qcl_processing_capability.dl_prs_qcl_processing_capability_per_band);
  free_nr_dl_prs_processing_capability(&c->nr_dl_prs_processing_capability);
  lpp_nr_ul_srs_capability_t *srs = &c->nr_ul_srs_capability;
  for (int i = 0; i < srs->srs_capability_band_list_length; i++) {
    lpp_srs_capability_per_band_t *b = &srs->srs_capability_per_band[i];
    if (b->olpc_srs_pos)
      free(b->olpc_srs_pos->max_number_path_loss_estimate_per_serving);
    free(b->olpc_srs_pos);
    free(b->spatial_relations_srs_pos);
  }
  free(srs->srs_capability_per_band);
  for (int i = 0; i < srs->srs_pos_resource_config_ca_band_list_length; i++) {
    free(srs->srs_pos_resources_per_band[i].max_number_ap_srs_pos_resources_per_bwp);
    free(srs->srs_pos_resources_per_band[i].max_number_sp_srs_pos_resources_per_bwp);
  }
  free(srs->srs_pos_resources_per_band);
  free(srs->max_number_srs_pos_path_loss_estimate_all_serving_cells);
  free(srs->max_number_srs_pos_spatial_relations_all_serving_cells);
}

void free_lpp_provide_capabilities(lpp_provide_capabilities_t *msg)
{
  DevAssert(msg != NULL);
  free_lpp_header(&msg->header);
  if (msg->nr_dl_tdoa_provide_capabilities) {
    free_lpp_nr_dl_tdoa_provide_capabilities(msg->nr_dl_tdoa_provide_capabilities);
    free(msg->nr_dl_tdoa_provide_capabilities);
  }
  if (msg->nr_multi_rtt_provide_capabilities) {
    free_lpp_nr_multi_rtt_provide_capabilities(msg->nr_multi_rtt_provide_capabilities);
    free(msg->nr_multi_rtt_provide_capabilities);
  }
}

#ifdef ENABLE_TESTS
static bool decode_pos_modes(const LPP_PositioningModes_t *in, uint8_t *modes)
{
  if (in->posModes.size < 1)
    return false;
  const uint8_t b = in->posModes.buf[0];
  *modes = ((b & 0x80) ? LPP_POS_MODE_STANDALONE : 0) | ((b & 0x40) ? LPP_POS_MODE_UE_BASED : 0)
           | ((b & 0x20) ? LPP_POS_MODE_UE_ASSISTED : 0);
  return true;
}

static bool decode_nr_dl_prs_resources_capability(const LPP_NR_DL_PRS_ResourcesCapability_r16_t *in,
                                                  lpp_nr_dl_prs_resources_capability_t *out)
{
  out->max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer = in->maxNrOfDL_PRS_ResourceSetPerTrpPerFrequencyLayer_r16;
  AssertError(in->maxNrOfTRP_AcrossFreqs_r16 <= LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N256,
              return false,
              "unsupported maxNrOfTRP-AcrossFreqs");
  out->max_nr_of_trp_across_freqs = in->maxNrOfTRP_AcrossFreqs_r16;
  out->max_nr_of_pos_layer = in->maxNrOfPosLayer_r16;

  out->dl_prs_resources_capability_band_list_length = in->dl_PRS_ResourcesCapabilityBandList_r16.list.count;
  out->dl_prs_resources_capability_per_band =
      calloc_or_fail(out->dl_prs_resources_capability_band_list_length, sizeof(*out->dl_prs_resources_capability_per_band));
  for (int i = 0; i < out->dl_prs_resources_capability_band_list_length; i++) {
    const LPP_DL_PRS_ResourcesCapabilityPerBand_r16_t *b = in->dl_PRS_ResourcesCapabilityBandList_r16.list.array[i];
    lpp_dl_prs_resources_capability_per_band_t *ob = &out->dl_prs_resources_capability_per_band[i];
    AssertError(b->maxNrOfDL_PRS_ResourcesPerResourceSet_r16 <= LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N64,
                return false,
                "unsupported maxNrOfDL-PRS-ResourcesPerResourceSet");
    AssertError(b->maxNrOfDL_PRS_ResourcesPerPositioningFrequencylayer_r16
                    <= LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N1024,
                return false,
                "unsupported maxNrOfDL-PRS-ResourcesPerPositioningFrequencylayer");
    ob->freq_band_indicator_nr = b->freqBandIndicatorNR_r16;
    ob->max_nr_of_dl_prs_resources_per_resource_set = b->maxNrOfDL_PRS_ResourcesPerResourceSet_r16;
    ob->max_nr_of_dl_prs_resources_per_positioning_frequencylayer = b->maxNrOfDL_PRS_ResourcesPerPositioningFrequencylayer_r16;
  }

  out->dl_prs_resources_band_combination_list_length = in->dl_PRS_ResourcesBandCombinationList_r16.list.count;
  out->dl_prs_resources_band_combination =
      calloc_or_fail(out->dl_prs_resources_band_combination_list_length, sizeof(*out->dl_prs_resources_band_combination));
  for (int i = 0; i < out->dl_prs_resources_band_combination_list_length; i++) {
    const LPP_DL_PRS_ResourcesBandCombination_r16_t *c = in->dl_PRS_ResourcesBandCombinationList_r16.list.array[i];
    lpp_dl_prs_resources_band_combination_t *oc = &out->dl_prs_resources_band_combination[i];
    oc->band_list_length = c->bandList_r16.list.count;
    oc->freq_band_indicator_nr = calloc_or_fail(oc->band_list_length, sizeof(*oc->freq_band_indicator_nr));
    for (int k = 0; k < oc->band_list_length; k++)
      oc->freq_band_indicator_nr[k] = *c->bandList_r16.list.array[k];
    const struct LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16 *all =
        &c->maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16;
    lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t *oa =
        &oc->max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
    switch (all->present) {
      case LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16_PR_fr1_Only_r16:
        AssertError(all->choice.fr1_Only_r16 <= LPP_FR1_ONLY_N2048, return false, "unsupported fr1-Only");
        oa->present = LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_ONLY;
        oa->choice.fr1_only = all->choice.fr1_Only_r16;
        break;
      case LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16_PR_fr2_Only_r16:
        AssertError(all->choice.fr2_Only_r16 <= LPP_FR2_ONLY_N2048, return false, "unsupported fr2-Only");
        oa->present = LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR2_ONLY;
        oa->choice.fr2_only = all->choice.fr2_Only_r16;
        break;
      case LPP_DL_PRS_ResourcesBandCombination_r16__maxNrOfDL_PRS_ResourcesAcrossAllFL_TRP_ResourceSet_r16_PR_fr1_FR2Mix_r16:
        AssertError(all->choice.fr1_FR2Mix_r16->fr1_r16 <= LPP_FR1_OF_FR1_FR2_MIX_N2048, return false, "unsupported fr1");
        AssertError(all->choice.fr1_FR2Mix_r16->fr2_r16 <= LPP_FR2_ONLY_N2048, return false, "unsupported fr2");
        oa->present = LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_FR2_MIX;
        oa->choice.fr1_fr2_mix.fr1 = all->choice.fr1_FR2Mix_r16->fr1_r16;
        oa->choice.fr1_fr2_mix.fr2 = all->choice.fr1_FR2Mix_r16->fr2_r16;
        break;
      default:
        return false;
    }
  }
  return true;
}

static bool decode_nr_dl_prs_qcl_processing_capability(const LPP_NR_DL_PRS_QCL_ProcessingCapability_r16_t *in,
                                                       lpp_nr_dl_prs_qcl_processing_capability_t *out)
{
  out->dl_prs_qcl_processing_capability_band_list_length = in->dl_PRS_QCL_ProcessingCapabilityBandList_r16.list.count;
  out->dl_prs_qcl_processing_capability_per_band = calloc_or_fail(out->dl_prs_qcl_processing_capability_band_list_length,
                                                                  sizeof(*out->dl_prs_qcl_processing_capability_per_band));
  for (int i = 0; i < out->dl_prs_qcl_processing_capability_band_list_length; i++) {
    const LPP_DL_PRS_QCL_ProcessingCapabilityPerBand_r16_t *b = in->dl_PRS_QCL_ProcessingCapabilityBandList_r16.list.array[i];
    lpp_dl_prs_qcl_processing_capability_per_band_t *ob = &out->dl_prs_qcl_processing_capability_per_band[i];
    ob->freq_band_indicator_nr = b->freqBandIndicatorNR_r16;
    ob->ssb_from_neigh_cell_as_qcl = b->ssb_FromNeighCellAsQCL_r16 != NULL;
    ob->prs_from_serv_neigh_cell_as_qcl = b->prs_FromServNeighCellAsQCL_r16 != NULL;
  }
  return true;
}

static bool decode_nr_dl_prs_processing_capability(const LPP_NR_DL_PRS_ProcessingCapability_r16_t *in,
                                                   lpp_nr_dl_prs_processing_capability_t *out)
{
  out->prs_processing_capability_band_list_length = in->prs_ProcessingCapabilityBandList_r16.list.count;
  out->prs_processing_capability_per_band =
      calloc_or_fail(out->prs_processing_capability_band_list_length, sizeof(*out->prs_processing_capability_per_band));
  for (int i = 0; i < out->prs_processing_capability_band_list_length; i++) {
    const LPP_PRS_ProcessingCapabilityPerBand_r16_t *b = in->prs_ProcessingCapabilityBandList_r16.list.array[i];
    lpp_prs_processing_capability_per_band_t *ob = &out->prs_processing_capability_per_band[i];
    ob->freq_band_indicator_nr = b->freqBandIndicatorNR_r16;
    const struct LPP_PRS_ProcessingCapabilityPerBand_r16__supportedBandwidthPRS_r16 *bw = &b->supportedBandwidthPRS_r16;
    lpp_supported_bandwidth_prs_t *obw = &ob->supported_bandwidth_prs;
    if (bw->present == LPP_PRS_ProcessingCapabilityPerBand_r16__supportedBandwidthPRS_r16_PR_fr1) {
      AssertError(bw->choice.fr1 <= LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ100, return false, "unsupported fr1");
      obw->present = LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR1;
      obw->choice.fr1 = bw->choice.fr1;
    } else if (bw->present == LPP_PRS_ProcessingCapabilityPerBand_r16__supportedBandwidthPRS_r16_PR_fr2) {
      AssertError(bw->choice.fr2 <= LPP_SUPPORTED_BANDWIDTH_PRS_FR2_MHZ400, return false, "unsupported fr2");
      obw->present = LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR2;
      obw->choice.fr2 = bw->choice.fr2;
    } else {
      return false;
    }
    AssertError(b->dl_PRS_BufferType_r16 <= LPP_DL_PRS_BUFFER_TYPE_TYPE2, return false, "unsupported dl-PRS-BufferType");
    ob->dl_prs_buffer_type = b->dl_PRS_BufferType_r16;
    const struct LPP_PRS_ProcessingCapabilityPerBand_r16__durationOfPRS_Processing_r16 *dur = &b->durationOfPRS_Processing_r16;
    AssertError(dur->durationOfPRS_ProcessingSymbols_r16 <= LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N50,
                return false,
                "unsupported durationOfPRS-ProcessingSymbols");
    AssertError(dur->durationOfPRS_ProcessingSymbolsInEveryTms_r16 <= LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N1280,
                return false,
                "unsupported durationOfPRS-ProcessingSymbolsInEveryTms");
    lpp_duration_of_prs_processing_t *od = &ob->duration_of_prs_processing;
    od->duration_of_prs_processing_symbols = dur->durationOfPRS_ProcessingSymbols_r16;
    od->duration_of_prs_processing_symbols_in_every_tms = dur->durationOfPRS_ProcessingSymbolsInEveryTms_r16;
    const struct LPP_PRS_ProcessingCapabilityPerBand_r16__maxNumOfDL_PRS_ResProcessedPerSlot_r16 *slot =
        &b->maxNumOfDL_PRS_ResProcessedPerSlot_r16;
    lpp_max_num_of_dl_prs_res_processed_per_slot_t *os = &ob->max_num_of_dl_prs_res_processed_per_slot;
    _LPP_DECODE_OPTIONAL(slot->scs15_r16, 0, LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N64, os->scs15);
    _LPP_DECODE_OPTIONAL(slot->scs30_r16, 0, LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N64, os->scs30);
    _LPP_DECODE_OPTIONAL(slot->scs60_r16, 0, LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N64, os->scs60);
    _LPP_DECODE_OPTIONAL(slot->scs120_r16, 0, LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N64, os->scs120);
  }
  out->max_supported_freq_layers = in->maxSupportedFreqLayers_r16;
  out->simul_lte_nr_prs = in->simulLTE_NR_PRS_r16 != NULL;
  return true;
}

static bool decode_nr_dl_tdoa_provide_capabilities(const LPP_NR_DL_TDOA_ProvideCapabilities_r16_t *in,
                                                   lpp_nr_dl_tdoa_provide_capabilities_t *out)
{
  AssertError(decode_pos_modes(&in->nr_DL_TDOA_Mode_r16, &out->nr_dl_tdoa_mode), return false, "empty positioning modes");
  if (!decode_nr_dl_prs_resources_capability(&in->nr_DL_TDOA_PRS_Capability_r16, &out->nr_dl_tdoa_prs_capability))
    return false;
  const LPP_NR_DL_TDOA_MeasurementCapability_r16_t *meas = &in->nr_DL_TDOA_MeasurementCapability_r16;
  lpp_nr_dl_tdoa_measurement_capability_t *om = &out->nr_dl_tdoa_measurement_capability;
  om->dl_rstd_measurement_per_pair_of_trp_fr1 = meas->dl_RSTD_MeasurementPerPairOfTRP_FR1_r16;
  om->dl_rstd_measurement_per_pair_of_trp_fr2 = meas->dl_RSTD_MeasurementPerPairOfTRP_FR2_r16;
  om->support_of_dl_prs_rsrp_meas_fr1 = meas->supportOfDL_PRS_RSRP_MeasFR1_r16 != NULL;
  om->support_of_dl_prs_rsrp_meas_fr2 = meas->supportOfDL_PRS_RSRP_MeasFR2_r16 != NULL;
  if (!decode_nr_dl_prs_qcl_processing_capability(&in->nr_DL_PRS_QCL_ProcessingCapability_r16,
                                                  &out->nr_dl_prs_qcl_processing_capability))
    return false;
  if (!decode_nr_dl_prs_processing_capability(&in->nr_DL_PRS_ProcessingCapability_r16, &out->nr_dl_prs_processing_capability))
    return false;
  out->additional_paths_report = in->additionalPathsReport_r16 != NULL;
  if (in->periodicalReporting_r16) {
    out->periodical_reporting = malloc_or_fail(sizeof(*out->periodical_reporting));
    AssertError(decode_pos_modes(in->periodicalReporting_r16, out->periodical_reporting), return false, "empty positioning modes");
  }
  return true;
}

static bool decode_nr_multi_rtt_measurement_capability(const LPP_NR_Multi_RTT_MeasurementCapability_r16_t *in,
                                                       lpp_nr_multi_rtt_measurement_capability_t *out)
{
  _LPP_DECODE_OPTIONAL(in->maxNrOfRx_TX_MeasFR1_r16, 1, 4, out->max_nr_of_rx_tx_meas_fr1);
  _LPP_DECODE_OPTIONAL(in->maxNrOfRx_TX_MeasFR2_r16, 1, 4, out->max_nr_of_rx_tx_meas_fr2);
  out->support_of_rsrp_meas_fr1 = in->supportOfRSRP_MeasFR1_r16 != NULL;
  out->support_of_rsrp_meas_fr2 = in->supportOfRSRP_MeasFR2_r16 != NULL;
  out->srs_assoc_prs_multi_layers_fr1 = in->srs_AssocPRS_MultiLayersFR1_r16 != NULL;
  out->srs_assoc_prs_multi_layers_fr2 = in->srs_AssocPRS_MultiLayersFR2_r16 != NULL;
  return true;
}

static bool decode_nr_ul_srs_capability(const LPP_NR_UL_SRS_Capability_r16_t *in, lpp_nr_ul_srs_capability_t *out)
{
  out->srs_capability_band_list_length = in->srs_CapabilityBandList_r16.list.count;
  out->srs_capability_per_band = calloc_or_fail(out->srs_capability_band_list_length, sizeof(*out->srs_capability_per_band));
  for (int i = 0; i < out->srs_capability_band_list_length; i++) {
    const LPP_SRS_CapabilityPerBand_r16_t *b = in->srs_CapabilityBandList_r16.list.array[i];
    lpp_srs_capability_per_band_t *ob = &out->srs_capability_per_band[i];
    ob->freq_band_indicator_nr = b->freqBandIndicatorNR_r16;
    if (b->olpc_SRS_Pos_r16) {
      const LPP_OLPC_SRS_Pos_r16_t *o = b->olpc_SRS_Pos_r16;
      ob->olpc_srs_pos = calloc_or_fail(1, sizeof(*ob->olpc_srs_pos));
      ob->olpc_srs_pos->olpc_srs_pos_based_on_prs_serving = o->olpc_SRS_PosBasedOnPRS_Serving_r16 != NULL;
      ob->olpc_srs_pos->olpc_srs_pos_based_on_ssb_neigh = o->olpc_SRS_PosBasedOnSSB_Neigh_r16 != NULL;
      ob->olpc_srs_pos->olpc_srs_pos_based_on_prs_neigh = o->olpc_SRS_PosBasedOnPRS_Neigh_r16 != NULL;
      _LPP_DECODE_OPTIONAL(o->maxNumberPathLossEstimatePerServing_r16,
                           0,
                           LPP_MAX_NUMBER_PATH_LOSS_ESTIMATE_PER_SERVING_N16,
                           ob->olpc_srs_pos->max_number_path_loss_estimate_per_serving);
    }
    if (b->spatialRelationsSRS_Pos_r16) {
      const LPP_SpatialRelationsSRS_Pos_r16_t *r = b->spatialRelationsSRS_Pos_r16;
      ob->spatial_relations_srs_pos = calloc_or_fail(1, sizeof(*ob->spatial_relations_srs_pos));
      lpp_spatial_relations_srs_pos_t *orel = ob->spatial_relations_srs_pos;
      orel->spatial_relation_srs_pos_based_on_ssb_serving = r->spatialRelation_SRS_PosBasedOnSSB_Serving_r16 != NULL;
      orel->spatial_relation_srs_pos_based_on_csi_rs_serving = r->spatialRelation_SRS_PosBasedOnCSI_RS_Serving_r16 != NULL;
      orel->spatial_relation_srs_pos_based_on_prs_serving = r->spatialRelation_SRS_PosBasedOnPRS_Serving_r16 != NULL;
      orel->spatial_relation_srs_pos_based_on_srs = r->spatialRelation_SRS_PosBasedOnSRS_r16 != NULL;
      orel->spatial_relation_srs_pos_based_on_ssb_neigh = r->spatialRelation_SRS_PosBasedOnSSB_Neigh_r16 != NULL;
      orel->spatial_relation_srs_pos_based_on_prs_neigh = r->spatialRelation_SRS_PosBasedOnPRS_Neigh_r16 != NULL;
    }
  }
  if (in->srs_PosResourceConfigCA_BandList_r16) {
    const struct LPP_NR_UL_SRS_Capability_r16__srs_PosResourceConfigCA_BandList_r16 *ca_list =
        in->srs_PosResourceConfigCA_BandList_r16;
    out->srs_pos_resource_config_ca_band_list_length = ca_list->list.count;
    out->srs_pos_resources_per_band = calloc_or_fail(ca_list->list.count, sizeof(*out->srs_pos_resources_per_band));
    for (int i = 0; i < ca_list->list.count; i++) {
      const LPP_SRS_PosResourcesPerBand_r16_t *b = ca_list->list.array[i];
      lpp_srs_pos_resources_per_band_t *ob = &out->srs_pos_resources_per_band[i];
      AssertError(b->maxNumberSRS_PosResourceSetsPerBWP_r16 <= LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N16
                      && b->maxNumberSRS_PosResourcesPerBWP_r16 <= LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N64
                      && b->maxNumberPeriodicSRS_PosResourcesPerBWP_r16 <= LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N64,
                  return false,
                  "unsupported SRS-PosResourcesPerBand");
      ob->freq_band_indicator_nr = b->freqBandIndicatorNR_r16;
      ob->max_number_srs_pos_resource_sets_per_bwp = b->maxNumberSRS_PosResourceSetsPerBWP_r16;
      ob->max_number_srs_pos_resources_per_bwp = b->maxNumberSRS_PosResourcesPerBWP_r16;
      ob->max_number_periodic_srs_pos_resources_per_bwp = b->maxNumberPeriodicSRS_PosResourcesPerBWP_r16;
      _LPP_DECODE_OPTIONAL(b->maxNumberAP_SRS_PosResourcesPerBWP_r16,
                           0,
                           LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N64,
                           ob->max_number_ap_srs_pos_resources_per_bwp);
      _LPP_DECODE_OPTIONAL(b->maxNumberSP_SRS_PosResourcesPerBWP_r16,
                           0,
                           LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N64,
                           ob->max_number_sp_srs_pos_resources_per_bwp);
    }
  }
  _LPP_DECODE_OPTIONAL(in->maxNumberSRS_PosPathLossEstimateAllServingCells_r16,
                       0,
                       LPP_MAX_NUMBER_SRS_POS_PATH_LOSS_ESTIMATE_ALL_SERVING_CELLS_N16,
                       out->max_number_srs_pos_path_loss_estimate_all_serving_cells);
  _LPP_DECODE_OPTIONAL(in->maxNumberSRS_PosSpatialRelationsAllServingCells_r16,
                       0,
                       LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N16,
                       out->max_number_srs_pos_spatial_relations_all_serving_cells);
  return true;
}

static bool decode_nr_multi_rtt_provide_capabilities(const LPP_NR_Multi_RTT_ProvideCapabilities_r16_t *in,
                                                     lpp_nr_multi_rtt_provide_capabilities_t *out)
{
  if (!decode_nr_dl_prs_resources_capability(&in->nr_Multi_RTT_PRS_Capability_r16, &out->nr_multi_rtt_prs_capability))
    return false;
  if (!decode_nr_multi_rtt_measurement_capability(&in->nr_Multi_RTT_MeasurementCapability_r16,
                                                  &out->nr_multi_rtt_measurement_capability))
    return false;
  if (!decode_nr_dl_prs_qcl_processing_capability(&in->nr_DL_PRS_QCL_ProcessingCapability_r16,
                                                  &out->nr_dl_prs_qcl_processing_capability))
    return false;
  if (!decode_nr_dl_prs_processing_capability(&in->nr_DL_PRS_ProcessingCapability_r16, &out->nr_dl_prs_processing_capability))
    return false;
  if (!decode_nr_ul_srs_capability(&in->nr_UL_SRS_Capability_r16, &out->nr_ul_srs_capability))
    return false;
  out->additional_paths_report = in->additionalPathsReport_r16 != NULL;
  out->periodical_reporting = in->periodicalReporting_r16 != NULL;
  return true;
}

int decode_lpp_provide_capabilities(lpp_provide_capabilities_t *out, const LPP_LPP_Message_t *pdu)
{
  DevAssert(out != NULL);
  memset(out, 0, sizeof(*out));
  AssertError(get_lpp_message_type(pdu) == LPP_LPP_MessageBody__c1_PR_provideCapabilities, return -1, "not a Provide Capabilities");
  if (!decode_lpp_header(&out->header, pdu))
    return -1;
  const LPP_ProvideCapabilities_t *provide = pdu->lpp_MessageBody->choice.c1->choice.provideCapabilities;
  AssertError(provide->criticalExtensions.present == LPP_ProvideCapabilities__criticalExtensions_PR_c1
                  && provide->criticalExtensions.choice.c1 != NULL
                  && provide->criticalExtensions.choice.c1->present
                         == LPP_ProvideCapabilities__criticalExtensions__c1_PR_provideCapabilities_r9,
              return -1,
              "unsupported criticalExtensions");
  const LPP_ProvideCapabilities_r9_IEs_t *ies = provide->criticalExtensions.choice.c1->choice.provideCapabilities_r9;
  if (ies == NULL || ies->ext2 == NULL)
    return 0;
  if (ies->ext2->nr_DL_TDOA_ProvideCapabilities_r16 != NULL) {
    out->nr_dl_tdoa_provide_capabilities = calloc_or_fail(1, sizeof(*out->nr_dl_tdoa_provide_capabilities));
    if (!decode_nr_dl_tdoa_provide_capabilities(ies->ext2->nr_DL_TDOA_ProvideCapabilities_r16,
                                                out->nr_dl_tdoa_provide_capabilities)) {
      free_lpp_provide_capabilities(out);
      return -1;
    }
  }
  if (ies->ext2->nr_Multi_RTT_ProvideCapabilities_r16 != NULL) {
    out->nr_multi_rtt_provide_capabilities = calloc_or_fail(1, sizeof(*out->nr_multi_rtt_provide_capabilities));
    if (!decode_nr_multi_rtt_provide_capabilities(ies->ext2->nr_Multi_RTT_ProvideCapabilities_r16,
                                                  out->nr_multi_rtt_provide_capabilities)) {
      free_lpp_provide_capabilities(out);
      return -1;
    }
  }
  return 0;
}

static bool eq_optional_scs(const lpp_max_num_of_dl_prs_res_processed_per_slot_pr *a,
                            const lpp_max_num_of_dl_prs_res_processed_per_slot_pr *b)
{
  if ((a != NULL) != (b != NULL))
    return false;
  return a == NULL || *a == *b;
}

static bool eq_nr_dl_prs_resources_capability(const lpp_nr_dl_prs_resources_capability_t *rx,
                                              const lpp_nr_dl_prs_resources_capability_t *ry)
{
  _EQ_CHECK_INT(rx->max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer,
                ry->max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer);
  _EQ_CHECK_INT(rx->max_nr_of_trp_across_freqs, ry->max_nr_of_trp_across_freqs);
  _EQ_CHECK_INT(rx->max_nr_of_pos_layer, ry->max_nr_of_pos_layer);
  _EQ_CHECK_INT(rx->dl_prs_resources_capability_band_list_length, ry->dl_prs_resources_capability_band_list_length);
  for (int i = 0; i < rx->dl_prs_resources_capability_band_list_length; i++) {
    const lpp_dl_prs_resources_capability_per_band_t *a = &rx->dl_prs_resources_capability_per_band[i];
    const lpp_dl_prs_resources_capability_per_band_t *b = &ry->dl_prs_resources_capability_per_band[i];
    _EQ_CHECK_INT(a->freq_band_indicator_nr, b->freq_band_indicator_nr);
    _EQ_CHECK_INT(a->max_nr_of_dl_prs_resources_per_resource_set, b->max_nr_of_dl_prs_resources_per_resource_set);
    _EQ_CHECK_INT(a->max_nr_of_dl_prs_resources_per_positioning_frequencylayer,
                  b->max_nr_of_dl_prs_resources_per_positioning_frequencylayer);
  }
  _EQ_CHECK_INT(rx->dl_prs_resources_band_combination_list_length, ry->dl_prs_resources_band_combination_list_length);
  for (int i = 0; i < rx->dl_prs_resources_band_combination_list_length; i++) {
    const lpp_dl_prs_resources_band_combination_t *a = &rx->dl_prs_resources_band_combination[i];
    const lpp_dl_prs_resources_band_combination_t *b = &ry->dl_prs_resources_band_combination[i];
    _EQ_CHECK_INT(a->band_list_length, b->band_list_length);
    for (int k = 0; k < a->band_list_length; k++)
      _EQ_CHECK_INT(a->freq_band_indicator_nr[k], b->freq_band_indicator_nr[k]);
    const lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t *ca =
        &a->max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
    const lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t *cb =
        &b->max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
    _EQ_CHECK_INT(ca->present, cb->present);
    switch (ca->present) {
      case LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_ONLY:
        _EQ_CHECK_INT(ca->choice.fr1_only, cb->choice.fr1_only);
        break;
      case LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR2_ONLY:
        _EQ_CHECK_INT(ca->choice.fr2_only, cb->choice.fr2_only);
        break;
      case LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_FR2_MIX:
        _EQ_CHECK_INT(ca->choice.fr1_fr2_mix.fr1, cb->choice.fr1_fr2_mix.fr1);
        _EQ_CHECK_INT(ca->choice.fr1_fr2_mix.fr2, cb->choice.fr1_fr2_mix.fr2);
        break;
      default:
        return false;
    }
  }
  return true;
}

static bool eq_nr_dl_prs_qcl_processing_capability(const lpp_nr_dl_prs_qcl_processing_capability_t *qx,
                                                   const lpp_nr_dl_prs_qcl_processing_capability_t *qy)
{
  _EQ_CHECK_INT(qx->dl_prs_qcl_processing_capability_band_list_length, qy->dl_prs_qcl_processing_capability_band_list_length);
  for (int i = 0; i < qx->dl_prs_qcl_processing_capability_band_list_length; i++) {
    const lpp_dl_prs_qcl_processing_capability_per_band_t *a = &qx->dl_prs_qcl_processing_capability_per_band[i];
    const lpp_dl_prs_qcl_processing_capability_per_band_t *b = &qy->dl_prs_qcl_processing_capability_per_band[i];
    _EQ_CHECK_INT(a->freq_band_indicator_nr, b->freq_band_indicator_nr);
    _EQ_CHECK_INT(a->ssb_from_neigh_cell_as_qcl, b->ssb_from_neigh_cell_as_qcl);
    _EQ_CHECK_INT(a->prs_from_serv_neigh_cell_as_qcl, b->prs_from_serv_neigh_cell_as_qcl);
  }
  return true;
}

static bool eq_nr_dl_prs_processing_capability(const lpp_nr_dl_prs_processing_capability_t *px,
                                               const lpp_nr_dl_prs_processing_capability_t *py)
{
  _EQ_CHECK_INT(px->prs_processing_capability_band_list_length, py->prs_processing_capability_band_list_length);
  for (int i = 0; i < px->prs_processing_capability_band_list_length; i++) {
    const lpp_prs_processing_capability_per_band_t *a = &px->prs_processing_capability_per_band[i];
    const lpp_prs_processing_capability_per_band_t *b = &py->prs_processing_capability_per_band[i];
    _EQ_CHECK_INT(a->freq_band_indicator_nr, b->freq_band_indicator_nr);
    const lpp_supported_bandwidth_prs_t *bwa = &a->supported_bandwidth_prs;
    const lpp_supported_bandwidth_prs_t *bwb = &b->supported_bandwidth_prs;
    _EQ_CHECK_INT(bwa->present, bwb->present);
    if (bwa->present == LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR1)
      _EQ_CHECK_INT(bwa->choice.fr1, bwb->choice.fr1);
    else
      _EQ_CHECK_INT(bwa->choice.fr2, bwb->choice.fr2);
    _EQ_CHECK_INT(a->dl_prs_buffer_type, b->dl_prs_buffer_type);
    const lpp_duration_of_prs_processing_t *da = &a->duration_of_prs_processing;
    const lpp_duration_of_prs_processing_t *db = &b->duration_of_prs_processing;
    _EQ_CHECK_INT(da->duration_of_prs_processing_symbols, db->duration_of_prs_processing_symbols);
    _EQ_CHECK_INT(da->duration_of_prs_processing_symbols_in_every_tms, db->duration_of_prs_processing_symbols_in_every_tms);
    const lpp_max_num_of_dl_prs_res_processed_per_slot_t *sa = &a->max_num_of_dl_prs_res_processed_per_slot;
    const lpp_max_num_of_dl_prs_res_processed_per_slot_t *sb = &b->max_num_of_dl_prs_res_processed_per_slot;
    if (!eq_optional_scs(sa->scs15, sb->scs15) || !eq_optional_scs(sa->scs30, sb->scs30) || !eq_optional_scs(sa->scs60, sb->scs60)
        || !eq_optional_scs(sa->scs120, sb->scs120)) {
      PRINT_ERROR("%s:%d: maxNumOfDL-PRS-ResProcessedPerSlot differ\n", __FILE__, __LINE__);
      return false;
    }
  }
  _EQ_CHECK_INT(px->max_supported_freq_layers, py->max_supported_freq_layers);
  _EQ_CHECK_INT(px->simul_lte_nr_prs, py->simul_lte_nr_prs);
  return true;
}

static bool eq_nr_dl_tdoa_provide_capabilities(const lpp_nr_dl_tdoa_provide_capabilities_t *x,
                                               const lpp_nr_dl_tdoa_provide_capabilities_t *y)
{
  _EQ_CHECK_INT(x->nr_dl_tdoa_mode, y->nr_dl_tdoa_mode);
  if (!eq_nr_dl_prs_resources_capability(&x->nr_dl_tdoa_prs_capability, &y->nr_dl_tdoa_prs_capability))
    return false;

  const lpp_nr_dl_tdoa_measurement_capability_t *mx = &x->nr_dl_tdoa_measurement_capability;
  const lpp_nr_dl_tdoa_measurement_capability_t *my = &y->nr_dl_tdoa_measurement_capability;
  _EQ_CHECK_INT(mx->dl_rstd_measurement_per_pair_of_trp_fr1, my->dl_rstd_measurement_per_pair_of_trp_fr1);
  _EQ_CHECK_INT(mx->dl_rstd_measurement_per_pair_of_trp_fr2, my->dl_rstd_measurement_per_pair_of_trp_fr2);
  _EQ_CHECK_INT(mx->support_of_dl_prs_rsrp_meas_fr1, my->support_of_dl_prs_rsrp_meas_fr1);
  _EQ_CHECK_INT(mx->support_of_dl_prs_rsrp_meas_fr2, my->support_of_dl_prs_rsrp_meas_fr2);

  if (!eq_nr_dl_prs_qcl_processing_capability(&x->nr_dl_prs_qcl_processing_capability, &y->nr_dl_prs_qcl_processing_capability))
    return false;
  if (!eq_nr_dl_prs_processing_capability(&x->nr_dl_prs_processing_capability, &y->nr_dl_prs_processing_capability))
    return false;
  _EQ_CHECK_INT(x->additional_paths_report, y->additional_paths_report);
  _EQ_CHECK_OPTIONAL_IE(x, y, periodical_reporting, _EQ_CHECK_INT);
  return true;
}

static bool eq_nr_multi_rtt_provide_capabilities(const lpp_nr_multi_rtt_provide_capabilities_t *x,
                                                 const lpp_nr_multi_rtt_provide_capabilities_t *y)
{
  if (!eq_nr_dl_prs_resources_capability(&x->nr_multi_rtt_prs_capability, &y->nr_multi_rtt_prs_capability))
    return false;

  const lpp_nr_multi_rtt_measurement_capability_t *mx = &x->nr_multi_rtt_measurement_capability;
  const lpp_nr_multi_rtt_measurement_capability_t *my = &y->nr_multi_rtt_measurement_capability;
  _EQ_CHECK_OPTIONAL_IE(mx, my, max_nr_of_rx_tx_meas_fr1, _EQ_CHECK_INT);
  _EQ_CHECK_OPTIONAL_IE(mx, my, max_nr_of_rx_tx_meas_fr2, _EQ_CHECK_INT);
  _EQ_CHECK_INT(mx->support_of_rsrp_meas_fr1, my->support_of_rsrp_meas_fr1);
  _EQ_CHECK_INT(mx->support_of_rsrp_meas_fr2, my->support_of_rsrp_meas_fr2);
  _EQ_CHECK_INT(mx->srs_assoc_prs_multi_layers_fr1, my->srs_assoc_prs_multi_layers_fr1);
  _EQ_CHECK_INT(mx->srs_assoc_prs_multi_layers_fr2, my->srs_assoc_prs_multi_layers_fr2);

  if (!eq_nr_dl_prs_qcl_processing_capability(&x->nr_dl_prs_qcl_processing_capability, &y->nr_dl_prs_qcl_processing_capability))
    return false;
  if (!eq_nr_dl_prs_processing_capability(&x->nr_dl_prs_processing_capability, &y->nr_dl_prs_processing_capability))
    return false;

  const lpp_nr_ul_srs_capability_t *sx = &x->nr_ul_srs_capability;
  const lpp_nr_ul_srs_capability_t *sy = &y->nr_ul_srs_capability;
  _EQ_CHECK_INT(sx->srs_capability_band_list_length, sy->srs_capability_band_list_length);
  for (int i = 0; i < sx->srs_capability_band_list_length; i++) {
    const lpp_srs_capability_per_band_t *a = &sx->srs_capability_per_band[i];
    const lpp_srs_capability_per_band_t *b = &sy->srs_capability_per_band[i];
    _EQ_CHECK_INT(a->freq_band_indicator_nr, b->freq_band_indicator_nr);
    _EQ_CHECK_OPTIONAL_PTR(a, b, olpc_srs_pos);
    if (a->olpc_srs_pos) {
      const lpp_olpc_srs_pos_t *oa = a->olpc_srs_pos;
      const lpp_olpc_srs_pos_t *ob = b->olpc_srs_pos;
      _EQ_CHECK_INT(oa->olpc_srs_pos_based_on_prs_serving, ob->olpc_srs_pos_based_on_prs_serving);
      _EQ_CHECK_INT(oa->olpc_srs_pos_based_on_ssb_neigh, ob->olpc_srs_pos_based_on_ssb_neigh);
      _EQ_CHECK_INT(oa->olpc_srs_pos_based_on_prs_neigh, ob->olpc_srs_pos_based_on_prs_neigh);
      _EQ_CHECK_OPTIONAL_IE(oa, ob, max_number_path_loss_estimate_per_serving, _EQ_CHECK_INT);
    }
    _EQ_CHECK_OPTIONAL_PTR(a, b, spatial_relations_srs_pos);
    if (a->spatial_relations_srs_pos) {
      const lpp_spatial_relations_srs_pos_t *ra = a->spatial_relations_srs_pos;
      const lpp_spatial_relations_srs_pos_t *rb = b->spatial_relations_srs_pos;
      _EQ_CHECK_INT(ra->spatial_relation_srs_pos_based_on_ssb_serving, rb->spatial_relation_srs_pos_based_on_ssb_serving);
      _EQ_CHECK_INT(ra->spatial_relation_srs_pos_based_on_csi_rs_serving, rb->spatial_relation_srs_pos_based_on_csi_rs_serving);
      _EQ_CHECK_INT(ra->spatial_relation_srs_pos_based_on_prs_serving, rb->spatial_relation_srs_pos_based_on_prs_serving);
      _EQ_CHECK_INT(ra->spatial_relation_srs_pos_based_on_srs, rb->spatial_relation_srs_pos_based_on_srs);
      _EQ_CHECK_INT(ra->spatial_relation_srs_pos_based_on_ssb_neigh, rb->spatial_relation_srs_pos_based_on_ssb_neigh);
      _EQ_CHECK_INT(ra->spatial_relation_srs_pos_based_on_prs_neigh, rb->spatial_relation_srs_pos_based_on_prs_neigh);
    }
  }
  _EQ_CHECK_INT(sx->srs_pos_resource_config_ca_band_list_length, sy->srs_pos_resource_config_ca_band_list_length);
  for (int i = 0; i < sx->srs_pos_resource_config_ca_band_list_length; i++) {
    const lpp_srs_pos_resources_per_band_t *a = &sx->srs_pos_resources_per_band[i];
    const lpp_srs_pos_resources_per_band_t *b = &sy->srs_pos_resources_per_band[i];
    _EQ_CHECK_INT(a->freq_band_indicator_nr, b->freq_band_indicator_nr);
    _EQ_CHECK_INT(a->max_number_srs_pos_resource_sets_per_bwp, b->max_number_srs_pos_resource_sets_per_bwp);
    _EQ_CHECK_INT(a->max_number_srs_pos_resources_per_bwp, b->max_number_srs_pos_resources_per_bwp);
    _EQ_CHECK_INT(a->max_number_periodic_srs_pos_resources_per_bwp, b->max_number_periodic_srs_pos_resources_per_bwp);
    _EQ_CHECK_OPTIONAL_IE(a, b, max_number_ap_srs_pos_resources_per_bwp, _EQ_CHECK_INT);
    _EQ_CHECK_OPTIONAL_IE(a, b, max_number_sp_srs_pos_resources_per_bwp, _EQ_CHECK_INT);
  }
  _EQ_CHECK_OPTIONAL_IE(sx, sy, max_number_srs_pos_path_loss_estimate_all_serving_cells, _EQ_CHECK_INT);
  _EQ_CHECK_OPTIONAL_IE(sx, sy, max_number_srs_pos_spatial_relations_all_serving_cells, _EQ_CHECK_INT);

  _EQ_CHECK_INT(x->additional_paths_report, y->additional_paths_report);
  _EQ_CHECK_INT(x->periodical_reporting, y->periodical_reporting);
  return true;
}

bool eq_lpp_provide_capabilities(const lpp_provide_capabilities_t *a, const lpp_provide_capabilities_t *b)
{
  _EQ_CHECK_OPTIONAL_PTR(a, b, nr_dl_tdoa_provide_capabilities);
  if (a->nr_dl_tdoa_provide_capabilities
      && !eq_nr_dl_tdoa_provide_capabilities(a->nr_dl_tdoa_provide_capabilities, b->nr_dl_tdoa_provide_capabilities))
    return false;
  _EQ_CHECK_OPTIONAL_PTR(a, b, nr_multi_rtt_provide_capabilities);
  if (a->nr_multi_rtt_provide_capabilities
      && !eq_nr_multi_rtt_provide_capabilities(a->nr_multi_rtt_provide_capabilities, b->nr_multi_rtt_provide_capabilities))
    return false;
  return eq_lpp_header(&a->header, &b->header);
}
#endif
