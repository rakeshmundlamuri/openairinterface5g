/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_location_information_transfer.h"
#include <string.h>
#include "common/utils/assertions.h"
#include "common/utils/oai_asn1.h"
#include "common/utils/utils.h"
#include "openair3/UTILS/conversions.h"
#include "lpp_ue_encoder.h"

static bool decode_common_ies(const LPP_CommonIEsRequestLocationInformation_t *in,
                              lpp_common_ies_request_location_information_t *out)
{
  AssertError(in->locationInformationType <= LPP_LOCATION_INFORMATION_TYPE_LOCATION_MEASUREMENTS_PREFERRED,
              return false,
              "unsupported locationInformationType");
  out->location_information_type = in->locationInformationType;

  if (in->triggeredReporting) {
    AssertError(in->triggeredReporting->reportingDuration >= 0 && in->triggeredReporting->reportingDuration <= 255,
                return false,
                "invalid reportingDuration");
    out->triggered_reporting = calloc_or_fail(1, sizeof(*out->triggered_reporting));
    out->triggered_reporting->cell_change = in->triggeredReporting->cellChange;
    out->triggered_reporting->reporting_duration = in->triggeredReporting->reportingDuration;
  }

  if (in->periodicalReporting) {
    const LPP_PeriodicalReportingCriteria_t *p = in->periodicalReporting;
    AssertError(!p->reportingAmount || *p->reportingAmount <= LPP_REPORTING_AMOUNT_RA_INFINITY,
                return false,
                "invalid reportingAmount");
    AssertError(p->reportingInterval <= LPP_REPORTING_INTERVAL_RI64, return false, "invalid reportingInterval");
    out->periodical_reporting = calloc_or_fail(1, sizeof(*out->periodical_reporting));
    out->periodical_reporting->reporting_amount = p->reportingAmount ? *p->reportingAmount : LPP_REPORTING_AMOUNT_RA_INFINITY;
    out->periodical_reporting->reporting_interval = p->reportingInterval;
  }

  if (in->qos) {
    const LPP_QoS_t *q = in->qos;
    out->qos = calloc_or_fail(1, sizeof(*out->qos));
    out->qos->vertical_coordinate_request = q->verticalCoordinateRequest;
    out->qos->velocity_request = q->velocityRequest;
    if (q->horizontalAccuracy) {
      AssertError(q->horizontalAccuracy->accuracy >= 0 && q->horizontalAccuracy->accuracy <= 127
                      && q->horizontalAccuracy->confidence >= 0 && q->horizontalAccuracy->confidence <= 100,
                  return false,
                  "invalid horizontalAccuracy");
      out->qos->horizontal_accuracy = calloc_or_fail(1, sizeof(*out->qos->horizontal_accuracy));
      out->qos->horizontal_accuracy->accuracy = q->horizontalAccuracy->accuracy;
      out->qos->horizontal_accuracy->confidence = q->horizontalAccuracy->confidence;
    }
    const long *time = q->responseTime ? &q->responseTime->time : NULL;
    _LPP_DECODE_OPTIONAL(time, 1, 128, out->qos->response_time);
  }

  _LPP_DECODE_OPTIONAL(in->environment, 0, LPP_ENVIRONMENT_MIXED_AREA, out->environment);
  return true;
}

static bool decode_nr_dl_tdoa_request(const LPP_NR_DL_TDOA_RequestLocationInformation_r16_t *in,
                                      lpp_nr_dl_tdoa_request_location_information_t *out)
{
  out->nr_dl_prs_rstd_measurement_info_request = in->nr_DL_PRS_RstdMeasurementInfoRequest_r16 != NULL;
  AssertError(in->nr_RequestedMeasurements_r16.size >= 1, return false, "empty nr-RequestedMeasurements");
  out->prs_rsrp_requested = in->nr_RequestedMeasurements_r16.buf[0] & 0x80;
  out->nr_assistance_availability = in->nr_AssistanceAvailability_r16;
  if (in->nr_DL_TDOA_ReportConfig_r16) {
    const LPP_NR_DL_TDOA_ReportConfig_r16_t *rc = in->nr_DL_TDOA_ReportConfig_r16;
    out->report_config = calloc_or_fail(1, sizeof(*out->report_config));
    _LPP_DECODE_OPTIONAL(rc->maxDL_PRS_RSTD_MeasurementsPerTRPPair_r16,
                         1,
                         4,
                         out->report_config->max_dl_prs_rstd_measurements_per_trp_pair);
    _LPP_DECODE_OPTIONAL(rc->timingReportingGranularityFactor_r16, 0, 5, out->report_config->timing_reporting_granularity_factor);
  }
  out->additional_paths_requested = in->additionalPaths_r16 != NULL;
  return true;
}

static bool decode_nr_multi_rtt_request(const LPP_NR_Multi_RTT_RequestLocationInformation_r16_t *in,
                                        lpp_nr_multi_rtt_request_location_information_t *out)
{
  out->nr_ue_rx_tx_time_diff_measurement_info_request = in->nr_UE_RxTxTimeDiffMeasurementInfoRequest_r16 != NULL;
  AssertError(in->nr_RequestedMeasurements_r16.size >= 1, return false, "empty nr-RequestedMeasurements");
  out->prs_rsrp_requested = in->nr_RequestedMeasurements_r16.buf[0] & 0x80;
  out->nr_assistance_availability = in->nr_AssistanceAvailability_r16;
  const LPP_NR_Multi_RTT_ReportConfig_r16_t *rc = &in->nr_Multi_RTT_ReportConfig_r16;
  _LPP_DECODE_OPTIONAL(rc->maxDL_PRS_RxTxTimeDiffMeasPerTRP_r16, 1, 4, out->report_config.max_dl_prs_rx_tx_time_diff_meas_per_trp);
  _LPP_DECODE_OPTIONAL(rc->timingReportingGranularityFactor_r16, 0, 5, out->report_config.timing_reporting_granularity_factor);
  out->additional_paths_requested = in->additionalPaths_r16 != NULL;
  return true;
}

int decode_lpp_request_location_information(lpp_request_location_information_t *out, const LPP_LPP_Message_t *pdu)
{
  DevAssert(out != NULL);
  memset(out, 0, sizeof(*out));
  AssertError(get_lpp_message_type(pdu) == LPP_LPP_MessageBody__c1_PR_requestLocationInformation,
              return -1,
              "not a Request Location Information");
  if (!decode_lpp_header(&out->header, pdu))
    return -1;
  const LPP_RequestLocationInformation_t *req = pdu->lpp_MessageBody->choice.c1->choice.requestLocationInformation;
  AssertError(req->criticalExtensions.present == LPP_RequestLocationInformation__criticalExtensions_PR_c1
                  && req->criticalExtensions.choice.c1 != NULL
                  && req->criticalExtensions.choice.c1->present
                         == LPP_RequestLocationInformation__criticalExtensions__c1_PR_requestLocationInformation_r9,
              return -1,
              "unsupported criticalExtensions");
  const LPP_RequestLocationInformation_r9_IEs_t *ies = req->criticalExtensions.choice.c1->choice.requestLocationInformation_r9;
  if (ies == NULL)
    return 0;
  if (ies->commonIEsRequestLocationInformation) {
    out->common = calloc_or_fail(1, sizeof(*out->common));
    if (!decode_common_ies(ies->commonIEsRequestLocationInformation, out->common)) {
      free_lpp_request_location_information(out);
      return -1;
    }
  }
  if (ies->ext2 && ies->ext2->nr_DL_TDOA_RequestLocationInformation_r16) {
    out->nr_dl_tdoa = calloc_or_fail(1, sizeof(*out->nr_dl_tdoa));
    if (!decode_nr_dl_tdoa_request(ies->ext2->nr_DL_TDOA_RequestLocationInformation_r16, out->nr_dl_tdoa)) {
      free_lpp_request_location_information(out);
      return -1;
    }
  }
  if (ies->ext2 && ies->ext2->nr_Multi_RTT_RequestLocationInformation_r16) {
    out->nr_multi_rtt = calloc_or_fail(1, sizeof(*out->nr_multi_rtt));
    if (!decode_nr_multi_rtt_request(ies->ext2->nr_Multi_RTT_RequestLocationInformation_r16, out->nr_multi_rtt)) {
      free_lpp_request_location_information(out);
      return -1;
    }
  }
  return 0;
}

void free_lpp_request_location_information(lpp_request_location_information_t *msg)
{
  DevAssert(msg != NULL);
  free_lpp_header(&msg->header);
  if (msg->common) {
    free(msg->common->triggered_reporting);
    free(msg->common->periodical_reporting);
    if (msg->common->qos) {
      free(msg->common->qos->horizontal_accuracy);
      free(msg->common->qos->response_time);
    }
    free(msg->common->qos);
    free(msg->common->environment);
    free(msg->common);
  }
  if (msg->nr_dl_tdoa) {
    if (msg->nr_dl_tdoa->report_config) {
      free(msg->nr_dl_tdoa->report_config->max_dl_prs_rstd_measurements_per_trp_pair);
      free(msg->nr_dl_tdoa->report_config->timing_reporting_granularity_factor);
    }
    free(msg->nr_dl_tdoa->report_config);
    free(msg->nr_dl_tdoa);
  }
  if (msg->nr_multi_rtt) {
    free(msg->nr_multi_rtt->report_config.max_dl_prs_rx_tx_time_diff_meas_per_trp);
    free(msg->nr_multi_rtt->report_config.timing_reporting_granularity_factor);
    free(msg->nr_multi_rtt);
  }
}

static void encode_ncgi(const lpp_ncgi_t *in, LPP_NCGI_r15_t *out)
{
  const plmn_id_t *plmn = &in->plmn;
  const long mcc[] = {MCC_HUNDREDS(plmn->mcc), MCC_MNC_DECIMAL(plmn->mcc), MCC_MNC_DIGIT(plmn->mcc)};
  for (int i = 0; i < 3; i++) {
    asn1cSequenceAdd(out->mcc_r15.list, long, digit);
    *digit = mcc[i];
  }
  // a MNC of 2 digits has no hundreds
  const long mnc[] = {MCC_HUNDREDS(plmn->mnc), MCC_MNC_DECIMAL(plmn->mnc), MCC_MNC_DIGIT(plmn->mnc)};
  for (int i = 3 - plmn->mnc_digit_length; i < 3; i++) {
    asn1cSequenceAdd(out->mnc_r15.list, long, digit);
    *digit = mnc[i];
  }
  NR_CELL_ID_TO_BIT_STRING(in->nr_cell_identity, &out->nr_cellidentity_r15);
}

static void encode_timing_quality(const lpp_nr_timing_quality_t *in, LPP_NR_TimingQuality_r16_t *out)
{
  out->timingQualityValue_r16 = in->value;
  out->timingQualityResolution_r16 = in->resolution;
}

static void encode_time_stamp(const lpp_nr_time_stamp_t *in, LPP_NR_TimeStamp_r16_t *out)
{
  out->dl_PRS_ID_r16 = in->dl_prs_id;
  if (in->nr_phys_cell_id)
    asn1cCallocOne(out->nr_PhysCellID_r16, *in->nr_phys_cell_id);
  if (in->nr_cell_global_id) {
    asn1cCalloc(out->nr_CellGlobalID_r16, ncgi);
    encode_ncgi(in->nr_cell_global_id, ncgi);
  }
  if (in->nr_arfcn)
    asn1cCallocOne(out->nr_ARFCN_r16, *in->nr_arfcn);
  out->nr_SFN_r16 = in->nr_sfn;
  // the alternatives of the choice are all long, stored in the same union member
  out->nr_Slot_r16.present = LPP_NR_TimeStamp_r16__nr_Slot_r16_PR_scs15_r16 + in->nr_slot_scs;
  out->nr_Slot_r16.choice.scs15_r16 = in->nr_slot;
}

static void encode_additional_path_list(const lpp_nr_additional_path_t *in, int length, LPP_NR_AdditionalPathList_r16_t **out)
{
  if (length == 0)
    return;
  asn1cCalloc(*out, list);
  for (int i = 0; i < length; i++) {
    asn1cSequenceAdd(list->list, LPP_NR_AdditionalPath_r16_t, out_path);
    out_path->nr_RelativeTimeDifference_r16.present =
        LPP_NR_AdditionalPath_r16__nr_RelativeTimeDifference_r16_PR_k0_r16 + in[i].nr_relative_time_difference.k;
    out_path->nr_RelativeTimeDifference_r16.choice.k0_r16 = in[i].nr_relative_time_difference.value;
    if (in[i].nr_path_quality) {
      asn1cCalloc(out_path->nr_PathQuality_r16, quality);
      encode_timing_quality(in[i].nr_path_quality, quality);
    }
  }
}

static void encode_meas_element(const lpp_nr_dl_tdoa_meas_element_t *in, LPP_NR_DL_TDOA_MeasElement_r16_t *out)
{
  out->dl_PRS_ID_r16 = in->dl_prs_id;
  if (in->nr_phys_cell_id)
    asn1cCallocOne(out->nr_PhysCellID_r16, *in->nr_phys_cell_id);
  if (in->nr_cell_global_id) {
    asn1cCalloc(out->nr_CellGlobalID_r16, ncgi);
    encode_ncgi(in->nr_cell_global_id, ncgi);
  }
  if (in->nr_arfcn)
    asn1cCallocOne(out->nr_ARFCN_r16, *in->nr_arfcn);
  if (in->nr_dl_prs_resource_id)
    asn1cCallocOne(out->nr_DL_PRS_ResourceID_r16, *in->nr_dl_prs_resource_id);
  if (in->nr_dl_prs_resource_set_id)
    asn1cCallocOne(out->nr_DL_PRS_ResourceSetID_r16, *in->nr_dl_prs_resource_set_id);
  encode_time_stamp(&in->nr_time_stamp, &out->nr_TimeStamp_r16);
  out->nr_RSTD_r16.present = LPP_NR_DL_TDOA_MeasElement_r16__nr_RSTD_r16_PR_k0_r16 + in->nr_rstd.k;
  out->nr_RSTD_r16.choice.k0_r16 = in->nr_rstd.value;
  encode_additional_path_list(in->nr_additional_path_list, in->nr_additional_path_list_length, &out->nr_AdditionalPathList_r16);
  encode_timing_quality(&in->nr_timing_quality, &out->nr_TimingQuality_r16);
  if (in->nr_dl_prs_rsrp_result)
    asn1cCallocOne(out->nr_DL_PRS_RSRP_Result_r16, *in->nr_dl_prs_rsrp_result);
}

static void encode_signal_measurement_information(const lpp_nr_dl_tdoa_signal_measurement_information_t *in,
                                                  LPP_NR_DL_TDOA_SignalMeasurementInformation_r16_t *out)
{
  const lpp_dl_prs_id_info_t *ref = &in->dl_prs_reference_info;
  out->dl_PRS_ReferenceInfo_r16.dl_PRS_ID_r16 = ref->dl_prs_id;
  if (ref->nr_dl_prs_resource_id_list_length > 0) {
    asn1cCalloc(out->dl_PRS_ReferenceInfo_r16.nr_DL_PRS_ResourceID_List_r16, list);
    for (int i = 0; i < ref->nr_dl_prs_resource_id_list_length; i++) {
      asn1cSequenceAdd(list->list, LPP_NR_DL_PRS_ResourceID_r16_t, id);
      *id = ref->nr_dl_prs_resource_id_list[i];
    }
  }
  if (ref->nr_dl_prs_resource_set_id)
    asn1cCallocOne(out->dl_PRS_ReferenceInfo_r16.nr_DL_PRS_ResourceSetID_r16, *ref->nr_dl_prs_resource_set_id);
  for (int i = 0; i < in->nr_dl_tdoa_meas_list_length; i++) {
    asn1cSequenceAdd(out->nr_DL_TDOA_MeasList_r16.list, LPP_NR_DL_TDOA_MeasElement_r16_t, element);
    encode_meas_element(&in->nr_dl_tdoa_meas_list[i], element);
  }
}

static void encode_multi_rtt_meas_element(const lpp_nr_multi_rtt_meas_element_t *in, LPP_NR_Multi_RTT_MeasElement_r16_t *out)
{
  out->dl_PRS_ID_r16 = in->dl_prs_id;
  if (in->nr_phys_cell_id)
    asn1cCallocOne(out->nr_PhysCellID_r16, *in->nr_phys_cell_id);
  if (in->nr_cell_global_id) {
    asn1cCalloc(out->nr_CellGlobalID_r16, ncgi);
    encode_ncgi(in->nr_cell_global_id, ncgi);
  }
  if (in->nr_arfcn)
    asn1cCallocOne(out->nr_ARFCN_r16, *in->nr_arfcn);
  if (in->nr_dl_prs_resource_id)
    asn1cCallocOne(out->nr_DL_PRS_ResourceID_r16, *in->nr_dl_prs_resource_id);
  if (in->nr_dl_prs_resource_set_id)
    asn1cCallocOne(out->nr_DL_PRS_ResourceSetID_r16, *in->nr_dl_prs_resource_set_id);
  out->nr_UE_RxTxTimeDiff_r16.present =
      LPP_NR_Multi_RTT_MeasElement_r16__nr_UE_RxTxTimeDiff_r16_PR_k0_r16 + in->nr_ue_rx_tx_time_diff.k;
  out->nr_UE_RxTxTimeDiff_r16.choice.k0_r16 = in->nr_ue_rx_tx_time_diff.value;
  encode_additional_path_list(in->nr_additional_path_list, in->nr_additional_path_list_length, &out->nr_AdditionalPathList_r16);
  encode_time_stamp(&in->nr_time_stamp, &out->nr_TimeStamp_r16);
  encode_timing_quality(&in->nr_timing_quality, &out->nr_TimingQuality_r16);
  if (in->nr_dl_prs_rsrp_result)
    asn1cCallocOne(out->nr_DL_PRS_RSRP_Result_r16, *in->nr_dl_prs_rsrp_result);
}

static void encode_multi_rtt_signal_measurement_information(const lpp_nr_multi_rtt_signal_measurement_information_t *in,
                                                            LPP_NR_Multi_RTT_SignalMeasurementInformation_r16_t *out)
{
  for (int i = 0; i < in->nr_multi_rtt_meas_list_length; i++) {
    asn1cSequenceAdd(out->nr_Multi_RTT_MeasList_r16.list, LPP_NR_Multi_RTT_MeasElement_r16_t, element);
    encode_multi_rtt_meas_element(&in->nr_multi_rtt_meas_list[i], element);
  }
  if (in->nr_nta_offset)
    asn1cCallocOne(out->nr_NTA_Offset_r16, *in->nr_nta_offset);
}

static void free_time_stamp(lpp_nr_time_stamp_t *ts)
{
  free(ts->nr_phys_cell_id);
  free(ts->nr_cell_global_id);
  free(ts->nr_arfcn);
}

static void free_additional_path_list(lpp_nr_additional_path_t *list, int length)
{
  for (int i = 0; i < length; i++)
    free(list[i].nr_path_quality);
  free(list);
}

static void free_signal_measurement_information(lpp_nr_dl_tdoa_signal_measurement_information_t *info)
{
  free(info->dl_prs_reference_info.nr_dl_prs_resource_id_list);
  free(info->dl_prs_reference_info.nr_dl_prs_resource_set_id);
  for (int i = 0; i < info->nr_dl_tdoa_meas_list_length; i++) {
    lpp_nr_dl_tdoa_meas_element_t *e = &info->nr_dl_tdoa_meas_list[i];
    free(e->nr_phys_cell_id);
    free(e->nr_cell_global_id);
    free(e->nr_arfcn);
    free(e->nr_dl_prs_resource_id);
    free(e->nr_dl_prs_resource_set_id);
    free_time_stamp(&e->nr_time_stamp);
    free_additional_path_list(e->nr_additional_path_list, e->nr_additional_path_list_length);
    free(e->nr_dl_prs_rsrp_result);
  }
  free(info->nr_dl_tdoa_meas_list);
}

static void free_multi_rtt_signal_measurement_information(lpp_nr_multi_rtt_signal_measurement_information_t *info)
{
  for (int i = 0; i < info->nr_multi_rtt_meas_list_length; i++) {
    lpp_nr_multi_rtt_meas_element_t *e = &info->nr_multi_rtt_meas_list[i];
    free(e->nr_phys_cell_id);
    free(e->nr_cell_global_id);
    free(e->nr_arfcn);
    free(e->nr_dl_prs_resource_id);
    free(e->nr_dl_prs_resource_set_id);
    free_time_stamp(&e->nr_time_stamp);
    free_additional_path_list(e->nr_additional_path_list, e->nr_additional_path_list_length);
    free(e->nr_dl_prs_rsrp_result);
  }
  free(info->nr_multi_rtt_meas_list);
  free(info->nr_nta_offset);
}

// the extension holding the NR methods is only present with at least one method
static struct LPP_ProvideLocationInformation_r9_IEs__ext2 *get_provide_ext2(LPP_ProvideLocationInformation_r9_IEs_t *ies)
{
  if (ies->ext2 == NULL)
    ies->ext2 = calloc_or_fail(1, sizeof(*ies->ext2));
  return ies->ext2;
}

LPP_LPP_Message_t encode_lpp_provide_location_information(const lpp_provide_location_information_t *in)
{
  LPP_LPP_Message_t out = encode_lpp_header(&in->header, LPP_LPP_MessageBody__c1_PR_provideLocationInformation);
  struct LPP_LPP_MessageBody__c1 *c1 = out.lpp_MessageBody->choice.c1;
  asn1cCalloc(c1->choice.provideLocationInformation, provide);
  provide->criticalExtensions.present = LPP_ProvideLocationInformation__criticalExtensions_PR_c1;
  asn1cCalloc(provide->criticalExtensions.choice.c1, crit);
  crit->present = LPP_ProvideLocationInformation__criticalExtensions__c1_PR_provideLocationInformation_r9;
  asn1cCalloc(crit->choice.provideLocationInformation_r9, ies);
  // Only the location error and the errors of the NR DL-TDOA and NR Multi-RTT methods are supported
  if (in->common && in->common->location_error) {
    asn1cCalloc(ies->commonIEsProvideLocationInformation, common);
    asn1cCalloc(common->locationError, error);
    error->locationfailurecause = *in->common->location_error;
  }
  if (in->nr_dl_tdoa) {
    struct LPP_ProvideLocationInformation_r9_IEs__ext2 *ext2 = get_provide_ext2(ies);
    asn1cCalloc(ext2->nr_DL_TDOA_ProvideLocationInformation_r16, tdoa);
    if (in->nr_dl_tdoa->signal_measurement_information) {
      asn1cCalloc(tdoa->nr_DL_TDOA_SignalMeasurementInformation_r16, info);
      encode_signal_measurement_information(in->nr_dl_tdoa->signal_measurement_information, info);
    }
    if (in->nr_dl_tdoa->target_device_error_cause) {
      asn1cCalloc(tdoa->nr_DL_TDOA_Error_r16, error);
      error->present = LPP_NR_DL_TDOA_Error_r16_PR_targetDeviceErrorCauses_r16;
      asn1cCalloc(error->choice.targetDeviceErrorCauses_r16, cause);
      cause->cause_r16 = *in->nr_dl_tdoa->target_device_error_cause;
    }
  }
  if (in->nr_multi_rtt) {
    struct LPP_ProvideLocationInformation_r9_IEs__ext2 *ext2 = get_provide_ext2(ies);
    asn1cCalloc(ext2->nr_Multi_RTT_ProvideLocationInformation_r16, rtt);
    if (in->nr_multi_rtt->signal_measurement_information) {
      asn1cCalloc(rtt->nr_Multi_RTT_SignalMeasurementInformation_r16, info);
      encode_multi_rtt_signal_measurement_information(in->nr_multi_rtt->signal_measurement_information, info);
    }
    if (in->nr_multi_rtt->target_device_error_cause) {
      asn1cCalloc(rtt->nr_Multi_RTT_Error_r16, error);
      error->present = LPP_NR_Multi_RTT_Error_r16_PR_targetDeviceErrorCauses_r16;
      asn1cCalloc(error->choice.targetDeviceErrorCauses_r16, cause);
      cause->cause_r16 = *in->nr_multi_rtt->target_device_error_cause;
    }
  }
  return out;
}

void free_lpp_provide_location_information(lpp_provide_location_information_t *msg)
{
  DevAssert(msg != NULL);
  free_lpp_header(&msg->header);
  if (msg->common)
    free(msg->common->location_error);
  free(msg->common);
  if (msg->nr_dl_tdoa) {
    if (msg->nr_dl_tdoa->signal_measurement_information)
      free_signal_measurement_information(msg->nr_dl_tdoa->signal_measurement_information);
    free(msg->nr_dl_tdoa->signal_measurement_information);
    free(msg->nr_dl_tdoa->target_device_error_cause);
  }
  free(msg->nr_dl_tdoa);
  if (msg->nr_multi_rtt) {
    if (msg->nr_multi_rtt->signal_measurement_information)
      free_multi_rtt_signal_measurement_information(msg->nr_multi_rtt->signal_measurement_information);
    free(msg->nr_multi_rtt->signal_measurement_information);
    free(msg->nr_multi_rtt->target_device_error_cause);
  }
  free(msg->nr_multi_rtt);
}

int lpp_ue_handle_request_location_information(lpp_ue_info_t *info, const LPP_LPP_Message_t *pdu)
{
  DevAssert(info->response.buf == NULL);
  lpp_request_location_information_t req = {0};
  if (decode_lpp_request_location_information(&req, pdu) < 0) {
    LOG_E(NAS, "Invalid LPP Request Location Information\n");
    return -1;
  }
  LOG_I(NAS,
        "LPP Request Location Information received, transaction %d, type %d, NR DL-TDOA %srequested, NR Multi-RTT %srequested\n",
        req.header.transaction_number,
        req.common ? req.common->location_information_type : -1,
        req.nr_dl_tdoa ? "" : "not ",
        req.nr_multi_rtt ? "" : "not ");

  uint8_t sequence_number = info->sequence_number++;
  lpp_provide_location_information_t provide = {
      .header = {.initiator = req.header.initiator,
                 .transaction_number = req.header.transaction_number,
                 .end_transaction = true,
                 .sequence_number = &sequence_number,
                 .ack_indicator = req.header.ack_requested ? req.header.sequence_number : NULL}};
  // Without measurements, the requested methods are answered with an error
  lpp_nr_dl_tdoa_target_device_error_cause_pr tdoa_cause = LPP_NR_DL_TDOA_ERROR_UNABLE_TO_MEASURE_ANY_TRP;
  lpp_nr_dl_tdoa_provide_location_information_t tdoa = {.target_device_error_cause = &tdoa_cause};
  lpp_nr_multi_rtt_target_device_error_cause_pr rtt_cause = LPP_NR_MULTI_RTT_ERROR_UNABLE_TO_MEASURE_ANY_TRP;
  lpp_nr_multi_rtt_provide_location_information_t rtt = {.target_device_error_cause = &rtt_cause};
  lpp_location_failure_cause_pr failure_cause = LPP_LOCATION_FAILURE_CAUSE_REQUESTED_METHOD_NOT_SUPPORTED;
  lpp_common_ies_provide_location_information_t common = {.location_error = &failure_cause};
  if (info->dl_tdoa_measurements) {
    tdoa.signal_measurement_information = info->dl_tdoa_measurements;
    tdoa.target_device_error_cause = NULL;
  }
  if (info->multi_rtt_measurements) {
    rtt.signal_measurement_information = info->multi_rtt_measurements;
    rtt.target_device_error_cause = NULL;
  }
  if (req.nr_dl_tdoa)
    provide.nr_dl_tdoa = &tdoa;
  if (req.nr_multi_rtt)
    provide.nr_multi_rtt = &rtt;
  // none of the requested methods is supported
  if (!req.nr_dl_tdoa && !req.nr_multi_rtt)
    provide.common = &common;
  LPP_LPP_Message_t response = encode_lpp_provide_location_information(&provide);
  free_lpp_request_location_information(&req);

  uint8_t *buf = NULL;
  uint32_t len = 0;
  if (lpp_ue_encode_pdu(&response, &buf, &len) < 0) {
    LOG_E(NAS, "Cannot encode LPP Provide Location Information\n");
    return -1;
  }
  info->response = (byte_array_t){.buf = buf, .len = len};
  return 0;
}

#ifdef ENABLE_TESTS
static void encode_common_ies(const lpp_common_ies_request_location_information_t *in,
                              LPP_CommonIEsRequestLocationInformation_t *out)
{
  out->locationInformationType = in->location_information_type;
  if (in->triggered_reporting) {
    asn1cCalloc(out->triggeredReporting, tr);
    tr->cellChange = in->triggered_reporting->cell_change;
    tr->reportingDuration = in->triggered_reporting->reporting_duration;
  }
  if (in->periodical_reporting) {
    asn1cCalloc(out->periodicalReporting, p);
    // the default value is not encoded
    if (in->periodical_reporting->reporting_amount != LPP_REPORTING_AMOUNT_RA_INFINITY)
      asn1cCallocOne(p->reportingAmount, in->periodical_reporting->reporting_amount);
    p->reportingInterval = in->periodical_reporting->reporting_interval;
  }
  if (in->qos) {
    asn1cCalloc(out->qos, q);
    q->verticalCoordinateRequest = in->qos->vertical_coordinate_request;
    q->velocityRequest = in->qos->velocity_request;
    if (in->qos->horizontal_accuracy) {
      asn1cCalloc(q->horizontalAccuracy, ha);
      ha->accuracy = in->qos->horizontal_accuracy->accuracy;
      ha->confidence = in->qos->horizontal_accuracy->confidence;
    }
    if (in->qos->response_time) {
      asn1cCalloc(q->responseTime, rt);
      rt->time = *in->qos->response_time;
    }
  }
  if (in->environment)
    asn1cCallocOne(out->environment, *in->environment);
}

static void encode_nr_dl_tdoa_request(const lpp_nr_dl_tdoa_request_location_information_t *in,
                                      LPP_NR_DL_TDOA_RequestLocationInformation_r16_t *out)
{
  if (in->nr_dl_prs_rstd_measurement_info_request)
    asn1cCallocOne(out->nr_DL_PRS_RstdMeasurementInfoRequest_r16, 0);
  // nr-RequestedMeasurements: prsrsrpReq (0), 8 bits
  out->nr_RequestedMeasurements_r16.buf = calloc_or_fail(1, 1);
  out->nr_RequestedMeasurements_r16.size = 1;
  out->nr_RequestedMeasurements_r16.buf[0] = in->prs_rsrp_requested ? 0x80 : 0;
  out->nr_AssistanceAvailability_r16 = in->nr_assistance_availability;
  if (in->report_config) {
    asn1cCalloc(out->nr_DL_TDOA_ReportConfig_r16, rc);
    if (in->report_config->max_dl_prs_rstd_measurements_per_trp_pair)
      asn1cCallocOne(rc->maxDL_PRS_RSTD_MeasurementsPerTRPPair_r16, *in->report_config->max_dl_prs_rstd_measurements_per_trp_pair);
    if (in->report_config->timing_reporting_granularity_factor)
      asn1cCallocOne(rc->timingReportingGranularityFactor_r16, *in->report_config->timing_reporting_granularity_factor);
  }
  if (in->additional_paths_requested)
    asn1cCallocOne(out->additionalPaths_r16, 0);
}

static void encode_nr_multi_rtt_request(const lpp_nr_multi_rtt_request_location_information_t *in,
                                        LPP_NR_Multi_RTT_RequestLocationInformation_r16_t *out)
{
  if (in->nr_ue_rx_tx_time_diff_measurement_info_request)
    asn1cCallocOne(out->nr_UE_RxTxTimeDiffMeasurementInfoRequest_r16, 0);
  // nr-RequestedMeasurements: prsrsrpReq (0), 8 bits
  out->nr_RequestedMeasurements_r16.buf = calloc_or_fail(1, 1);
  out->nr_RequestedMeasurements_r16.size = 1;
  out->nr_RequestedMeasurements_r16.buf[0] = in->prs_rsrp_requested ? 0x80 : 0;
  out->nr_AssistanceAvailability_r16 = in->nr_assistance_availability;
  LPP_NR_Multi_RTT_ReportConfig_r16_t *rc = &out->nr_Multi_RTT_ReportConfig_r16;
  if (in->report_config.max_dl_prs_rx_tx_time_diff_meas_per_trp)
    asn1cCallocOne(rc->maxDL_PRS_RxTxTimeDiffMeasPerTRP_r16, *in->report_config.max_dl_prs_rx_tx_time_diff_meas_per_trp);
  if (in->report_config.timing_reporting_granularity_factor)
    asn1cCallocOne(rc->timingReportingGranularityFactor_r16, *in->report_config.timing_reporting_granularity_factor);
  if (in->additional_paths_requested)
    asn1cCallocOne(out->additionalPaths_r16, 0);
}

// the extension holding the NR methods is only present with at least one method
static struct LPP_RequestLocationInformation_r9_IEs__ext2 *get_ext2(LPP_RequestLocationInformation_r9_IEs_t *ies)
{
  if (ies->ext2 == NULL)
    ies->ext2 = calloc_or_fail(1, sizeof(*ies->ext2));
  return ies->ext2;
}

LPP_LPP_Message_t encode_lpp_request_location_information(const lpp_request_location_information_t *in)
{
  LPP_LPP_Message_t out = encode_lpp_header(&in->header, LPP_LPP_MessageBody__c1_PR_requestLocationInformation);
  struct LPP_LPP_MessageBody__c1 *c1 = out.lpp_MessageBody->choice.c1;
  asn1cCalloc(c1->choice.requestLocationInformation, req);
  req->criticalExtensions.present = LPP_RequestLocationInformation__criticalExtensions_PR_c1;
  asn1cCalloc(req->criticalExtensions.choice.c1, crit);
  crit->present = LPP_RequestLocationInformation__criticalExtensions__c1_PR_requestLocationInformation_r9;
  asn1cCalloc(crit->choice.requestLocationInformation_r9, ies);
  // Only the common IEs and the NR DL-TDOA and NR Multi-RTT methods OPTIONAL elements are supported
  if (in->common) {
    asn1cCalloc(ies->commonIEsRequestLocationInformation, common);
    encode_common_ies(in->common, common);
  }
  if (in->nr_dl_tdoa) {
    struct LPP_RequestLocationInformation_r9_IEs__ext2 *ext2 = get_ext2(ies);
    ext2->nr_DL_TDOA_RequestLocationInformation_r16 = calloc_or_fail(1, sizeof(*ext2->nr_DL_TDOA_RequestLocationInformation_r16));
    encode_nr_dl_tdoa_request(in->nr_dl_tdoa, ext2->nr_DL_TDOA_RequestLocationInformation_r16);
  }
  if (in->nr_multi_rtt) {
    struct LPP_RequestLocationInformation_r9_IEs__ext2 *ext2 = get_ext2(ies);
    ext2->nr_Multi_RTT_RequestLocationInformation_r16 =
        calloc_or_fail(1, sizeof(*ext2->nr_Multi_RTT_RequestLocationInformation_r16));
    encode_nr_multi_rtt_request(in->nr_multi_rtt, ext2->nr_Multi_RTT_RequestLocationInformation_r16);
  }
  return out;
}

static bool eq_common_ies(const lpp_common_ies_request_location_information_t *a,
                          const lpp_common_ies_request_location_information_t *b)
{
  _EQ_CHECK_INT(a->location_information_type, b->location_information_type);
  _EQ_CHECK_OPTIONAL_PTR(a, b, triggered_reporting);
  if (a->triggered_reporting) {
    _EQ_CHECK_INT(a->triggered_reporting->cell_change, b->triggered_reporting->cell_change);
    _EQ_CHECK_INT(a->triggered_reporting->reporting_duration, b->triggered_reporting->reporting_duration);
  }
  _EQ_CHECK_OPTIONAL_PTR(a, b, periodical_reporting);
  if (a->periodical_reporting) {
    _EQ_CHECK_INT(a->periodical_reporting->reporting_amount, b->periodical_reporting->reporting_amount);
    _EQ_CHECK_INT(a->periodical_reporting->reporting_interval, b->periodical_reporting->reporting_interval);
  }
  _EQ_CHECK_OPTIONAL_PTR(a, b, qos);
  if (a->qos) {
    const lpp_qos_t *qa = a->qos;
    const lpp_qos_t *qb = b->qos;
    _EQ_CHECK_INT(qa->vertical_coordinate_request, qb->vertical_coordinate_request);
    _EQ_CHECK_INT(qa->velocity_request, qb->velocity_request);
    _EQ_CHECK_OPTIONAL_PTR(qa, qb, horizontal_accuracy);
    if (qa->horizontal_accuracy) {
      _EQ_CHECK_INT(qa->horizontal_accuracy->accuracy, qb->horizontal_accuracy->accuracy);
      _EQ_CHECK_INT(qa->horizontal_accuracy->confidence, qb->horizontal_accuracy->confidence);
    }
    _EQ_CHECK_OPTIONAL_IE(qa, qb, response_time, _EQ_CHECK_INT);
  }
  _EQ_CHECK_OPTIONAL_IE(a, b, environment, _EQ_CHECK_INT);
  return true;
}

bool eq_lpp_request_location_information(const lpp_request_location_information_t *a, const lpp_request_location_information_t *b)
{
  _EQ_CHECK_OPTIONAL_PTR(a, b, common);
  if (a->common && !eq_common_ies(a->common, b->common))
    return false;
  _EQ_CHECK_OPTIONAL_PTR(a, b, nr_dl_tdoa);
  if (a->nr_dl_tdoa) {
    const lpp_nr_dl_tdoa_request_location_information_t *da = a->nr_dl_tdoa;
    const lpp_nr_dl_tdoa_request_location_information_t *db = b->nr_dl_tdoa;
    _EQ_CHECK_INT(da->nr_dl_prs_rstd_measurement_info_request, db->nr_dl_prs_rstd_measurement_info_request);
    _EQ_CHECK_INT(da->prs_rsrp_requested, db->prs_rsrp_requested);
    _EQ_CHECK_INT(da->nr_assistance_availability, db->nr_assistance_availability);
    _EQ_CHECK_OPTIONAL_PTR(da, db, report_config);
    if (da->report_config) {
      _EQ_CHECK_OPTIONAL_IE(da->report_config, db->report_config, max_dl_prs_rstd_measurements_per_trp_pair, _EQ_CHECK_INT);
      _EQ_CHECK_OPTIONAL_IE(da->report_config, db->report_config, timing_reporting_granularity_factor, _EQ_CHECK_INT);
    }
    _EQ_CHECK_INT(da->additional_paths_requested, db->additional_paths_requested);
  }
  _EQ_CHECK_OPTIONAL_PTR(a, b, nr_multi_rtt);
  if (a->nr_multi_rtt) {
    const lpp_nr_multi_rtt_request_location_information_t *ma = a->nr_multi_rtt;
    const lpp_nr_multi_rtt_request_location_information_t *mb = b->nr_multi_rtt;
    _EQ_CHECK_INT(ma->nr_ue_rx_tx_time_diff_measurement_info_request, mb->nr_ue_rx_tx_time_diff_measurement_info_request);
    _EQ_CHECK_INT(ma->prs_rsrp_requested, mb->prs_rsrp_requested);
    _EQ_CHECK_INT(ma->nr_assistance_availability, mb->nr_assistance_availability);
    _EQ_CHECK_OPTIONAL_IE(&ma->report_config, &mb->report_config, max_dl_prs_rx_tx_time_diff_meas_per_trp, _EQ_CHECK_INT);
    _EQ_CHECK_OPTIONAL_IE(&ma->report_config, &mb->report_config, timing_reporting_granularity_factor, _EQ_CHECK_INT);
    _EQ_CHECK_INT(ma->additional_paths_requested, mb->additional_paths_requested);
  }
  return eq_lpp_header(&a->header, &b->header);
}

// range of the value of the alternatives k0..k5 of nr-RSTD-r16 and of nr-RelativeTimeDifference-r16
static const uint32_t rstd_max[] = {1970049, 985025, 492513, 246257, 123129, 61565};
static const uint32_t relative_time_difference_max[] = {16351, 8176, 4088, 2044, 1022, 511};
static const uint8_t slot_max[] = {9, 19, 39, 79};

static bool decode_ncgi(const LPP_NCGI_r15_t *in, lpp_ncgi_t **out)
{
  AssertError(in->mcc_r15.list.count == 3 && in->mnc_r15.list.count >= 2 && in->mnc_r15.list.count <= 3,
              return false,
              "invalid mcc or mnc length");
  AssertError(in->nr_cellidentity_r15.size == 5 && in->nr_cellidentity_r15.bits_unused == 4,
              return false,
              "invalid nr-cellidentity");
  *out = calloc_or_fail(1, sizeof(**out));
  plmn_id_t *plmn = &(*out)->plmn;
  for (int i = 0; i < 3; i++) {
    AssertError(*in->mcc_r15.list.array[i] >= 0 && *in->mcc_r15.list.array[i] <= 9, return false, "invalid mcc digit");
    plmn->mcc = plmn->mcc * 10 + *in->mcc_r15.list.array[i];
  }
  plmn->mnc_digit_length = in->mnc_r15.list.count;
  for (int i = 0; i < plmn->mnc_digit_length; i++) {
    AssertError(*in->mnc_r15.list.array[i] >= 0 && *in->mnc_r15.list.array[i] <= 9, return false, "invalid mnc digit");
    plmn->mnc = plmn->mnc * 10 + *in->mnc_r15.list.array[i];
  }
  BIT_STRING_TO_NR_CELL_IDENTITY(&in->nr_cellidentity_r15, (*out)->nr_cell_identity);
  return true;
}

static bool decode_timing_quality(const LPP_NR_TimingQuality_r16_t *in, lpp_nr_timing_quality_t *out)
{
  AssertError(in->timingQualityValue_r16 >= 0 && in->timingQualityValue_r16 <= 31
                  && in->timingQualityResolution_r16 <= LPP_NR_TIMING_QUALITY_RESOLUTION_M30,
              return false,
              "invalid timing quality");
  out->value = in->timingQualityValue_r16;
  out->resolution = in->timingQualityResolution_r16;
  return true;
}

static bool decode_time_stamp(const LPP_NR_TimeStamp_r16_t *in, lpp_nr_time_stamp_t *out)
{
  AssertError(in->dl_PRS_ID_r16 >= 0 && in->dl_PRS_ID_r16 <= 255 && in->nr_SFN_r16 >= 0 && in->nr_SFN_r16 <= 1023,
              return false,
              "invalid time stamp");
  out->dl_prs_id = in->dl_PRS_ID_r16;
  out->nr_sfn = in->nr_SFN_r16;
  _LPP_DECODE_OPTIONAL(in->nr_PhysCellID_r16, 0, 1007, out->nr_phys_cell_id);
  if (in->nr_CellGlobalID_r16 && !decode_ncgi(in->nr_CellGlobalID_r16, &out->nr_cell_global_id))
    return false;
  _LPP_DECODE_OPTIONAL(in->nr_ARFCN_r16, 0, 3279165, out->nr_arfcn);
  AssertError(in->nr_Slot_r16.present >= LPP_NR_TimeStamp_r16__nr_Slot_r16_PR_scs15_r16, return false, "no nr-Slot");
  out->nr_slot_scs = in->nr_Slot_r16.present - LPP_NR_TimeStamp_r16__nr_Slot_r16_PR_scs15_r16;
  AssertError(in->nr_Slot_r16.choice.scs15_r16 >= 0 && in->nr_Slot_r16.choice.scs15_r16 <= slot_max[out->nr_slot_scs],
              return false,
              "invalid nr-Slot");
  out->nr_slot = in->nr_Slot_r16.choice.scs15_r16;
  return true;
}

static bool decode_additional_path_list(const LPP_NR_AdditionalPathList_r16_t *in, uint8_t *length, lpp_nr_additional_path_t **out)
{
  const int count = in->list.count;
  AssertError(count >= 1 && count <= 2, return false, "invalid nr-AdditionalPathList");
  *length = count;
  *out = calloc_or_fail(count, sizeof(**out));
  for (int i = 0; i < count; i++) {
    const LPP_NR_AdditionalPath_r16_t *path = in->list.array[i];
    lpp_nr_additional_path_t *out_path = &(*out)[i];
    AssertError(path->nr_RelativeTimeDifference_r16.present >= LPP_NR_AdditionalPath_r16__nr_RelativeTimeDifference_r16_PR_k0_r16,
                return false,
                "no nr-RelativeTimeDifference");
    out_path->nr_relative_time_difference.k =
        path->nr_RelativeTimeDifference_r16.present - LPP_NR_AdditionalPath_r16__nr_RelativeTimeDifference_r16_PR_k0_r16;
    AssertError(path->nr_RelativeTimeDifference_r16.choice.k0_r16 >= 0
                    && path->nr_RelativeTimeDifference_r16.choice.k0_r16
                           <= relative_time_difference_max[out_path->nr_relative_time_difference.k],
                return false,
                "invalid nr-RelativeTimeDifference");
    out_path->nr_relative_time_difference.value = path->nr_RelativeTimeDifference_r16.choice.k0_r16;
    if (path->nr_PathQuality_r16) {
      out_path->nr_path_quality = calloc_or_fail(1, sizeof(*out_path->nr_path_quality));
      if (!decode_timing_quality(path->nr_PathQuality_r16, out_path->nr_path_quality))
        return false;
    }
  }
  return true;
}

static bool decode_meas_element(const LPP_NR_DL_TDOA_MeasElement_r16_t *in, lpp_nr_dl_tdoa_meas_element_t *out)
{
  AssertError(in->dl_PRS_ID_r16 >= 0 && in->dl_PRS_ID_r16 <= 255, return false, "invalid dl-PRS-ID");
  out->dl_prs_id = in->dl_PRS_ID_r16;
  _LPP_DECODE_OPTIONAL(in->nr_PhysCellID_r16, 0, 1007, out->nr_phys_cell_id);
  if (in->nr_CellGlobalID_r16 && !decode_ncgi(in->nr_CellGlobalID_r16, &out->nr_cell_global_id))
    return false;
  _LPP_DECODE_OPTIONAL(in->nr_ARFCN_r16, 0, 3279165, out->nr_arfcn);
  _LPP_DECODE_OPTIONAL(in->nr_DL_PRS_ResourceID_r16, 0, 63, out->nr_dl_prs_resource_id);
  _LPP_DECODE_OPTIONAL(in->nr_DL_PRS_ResourceSetID_r16, 0, 7, out->nr_dl_prs_resource_set_id);
  if (!decode_time_stamp(&in->nr_TimeStamp_r16, &out->nr_time_stamp))
    return false;
  AssertError(in->nr_RSTD_r16.present >= LPP_NR_DL_TDOA_MeasElement_r16__nr_RSTD_r16_PR_k0_r16, return false, "no nr-RSTD");
  out->nr_rstd.k = in->nr_RSTD_r16.present - LPP_NR_DL_TDOA_MeasElement_r16__nr_RSTD_r16_PR_k0_r16;
  AssertError(in->nr_RSTD_r16.choice.k0_r16 >= 0 && in->nr_RSTD_r16.choice.k0_r16 <= rstd_max[out->nr_rstd.k],
              return false,
              "invalid nr-RSTD");
  out->nr_rstd.value = in->nr_RSTD_r16.choice.k0_r16;
  if (in->nr_AdditionalPathList_r16
      && !decode_additional_path_list(in->nr_AdditionalPathList_r16,
                                      &out->nr_additional_path_list_length,
                                      &out->nr_additional_path_list))
    return false;
  if (!decode_timing_quality(&in->nr_TimingQuality_r16, &out->nr_timing_quality))
    return false;
  _LPP_DECODE_OPTIONAL(in->nr_DL_PRS_RSRP_Result_r16, 0, 126, out->nr_dl_prs_rsrp_result);
  return true;
}

static bool decode_signal_measurement_information(const LPP_NR_DL_TDOA_SignalMeasurementInformation_r16_t *in,
                                                  lpp_nr_dl_tdoa_signal_measurement_information_t *out)
{
  const LPP_DL_PRS_ID_Info_r16_t *ref = &in->dl_PRS_ReferenceInfo_r16;
  AssertError(ref->dl_PRS_ID_r16 >= 0 && ref->dl_PRS_ID_r16 <= 255, return false, "invalid dl-PRS-ID of the reference");
  out->dl_prs_reference_info.dl_prs_id = ref->dl_PRS_ID_r16;
  if (ref->nr_DL_PRS_ResourceID_List_r16) {
    const int count = ref->nr_DL_PRS_ResourceID_List_r16->list.count;
    AssertError(count >= 1 && count <= 64, return false, "invalid nr-DL-PRS-ResourceID-List");
    out->dl_prs_reference_info.nr_dl_prs_resource_id_list_length = count;
    out->dl_prs_reference_info.nr_dl_prs_resource_id_list = calloc_or_fail(count, 1);
    for (int i = 0; i < count; i++) {
      const long id = *ref->nr_DL_PRS_ResourceID_List_r16->list.array[i];
      AssertError(id >= 0 && id <= 63, return false, "invalid nr-DL-PRS-ResourceID");
      out->dl_prs_reference_info.nr_dl_prs_resource_id_list[i] = id;
    }
  }
  _LPP_DECODE_OPTIONAL(ref->nr_DL_PRS_ResourceSetID_r16, 0, 7, out->dl_prs_reference_info.nr_dl_prs_resource_set_id);
  const int count = in->nr_DL_TDOA_MeasList_r16.list.count;
  AssertError(count >= 1 && count <= 256, return false, "invalid nr-DL-TDOA-MeasList");
  out->nr_dl_tdoa_meas_list_length = count;
  out->nr_dl_tdoa_meas_list = calloc_or_fail(count, sizeof(*out->nr_dl_tdoa_meas_list));
  for (int i = 0; i < count; i++) {
    if (!decode_meas_element(in->nr_DL_TDOA_MeasList_r16.list.array[i], &out->nr_dl_tdoa_meas_list[i]))
      return false;
  }
  return true;
}

static bool decode_multi_rtt_meas_element(const LPP_NR_Multi_RTT_MeasElement_r16_t *in, lpp_nr_multi_rtt_meas_element_t *out)
{
  AssertError(in->dl_PRS_ID_r16 >= 0 && in->dl_PRS_ID_r16 <= 255, return false, "invalid dl-PRS-ID");
  out->dl_prs_id = in->dl_PRS_ID_r16;
  _LPP_DECODE_OPTIONAL(in->nr_PhysCellID_r16, 0, 1007, out->nr_phys_cell_id);
  if (in->nr_CellGlobalID_r16 && !decode_ncgi(in->nr_CellGlobalID_r16, &out->nr_cell_global_id))
    return false;
  _LPP_DECODE_OPTIONAL(in->nr_ARFCN_r16, 0, 3279165, out->nr_arfcn);
  _LPP_DECODE_OPTIONAL(in->nr_DL_PRS_ResourceID_r16, 0, 63, out->nr_dl_prs_resource_id);
  _LPP_DECODE_OPTIONAL(in->nr_DL_PRS_ResourceSetID_r16, 0, 7, out->nr_dl_prs_resource_set_id);
  AssertError(in->nr_UE_RxTxTimeDiff_r16.present >= LPP_NR_Multi_RTT_MeasElement_r16__nr_UE_RxTxTimeDiff_r16_PR_k0_r16,
              return false,
              "no nr-UE-RxTxTimeDiff");
  out->nr_ue_rx_tx_time_diff.k =
      in->nr_UE_RxTxTimeDiff_r16.present - LPP_NR_Multi_RTT_MeasElement_r16__nr_UE_RxTxTimeDiff_r16_PR_k0_r16;
  // same ranges as nr-RSTD-r16
  AssertError(in->nr_UE_RxTxTimeDiff_r16.choice.k0_r16 >= 0
                  && in->nr_UE_RxTxTimeDiff_r16.choice.k0_r16 <= rstd_max[out->nr_ue_rx_tx_time_diff.k],
              return false,
              "invalid nr-UE-RxTxTimeDiff");
  out->nr_ue_rx_tx_time_diff.value = in->nr_UE_RxTxTimeDiff_r16.choice.k0_r16;
  if (in->nr_AdditionalPathList_r16
      && !decode_additional_path_list(in->nr_AdditionalPathList_r16,
                                      &out->nr_additional_path_list_length,
                                      &out->nr_additional_path_list))
    return false;
  if (!decode_time_stamp(&in->nr_TimeStamp_r16, &out->nr_time_stamp))
    return false;
  if (!decode_timing_quality(&in->nr_TimingQuality_r16, &out->nr_timing_quality))
    return false;
  _LPP_DECODE_OPTIONAL(in->nr_DL_PRS_RSRP_Result_r16, 0, 126, out->nr_dl_prs_rsrp_result);
  return true;
}

static bool decode_multi_rtt_signal_measurement_information(const LPP_NR_Multi_RTT_SignalMeasurementInformation_r16_t *in,
                                                            lpp_nr_multi_rtt_signal_measurement_information_t *out)
{
  const int count = in->nr_Multi_RTT_MeasList_r16.list.count;
  AssertError(count >= 1 && count <= 256, return false, "invalid nr-Multi-RTT-MeasList");
  out->nr_multi_rtt_meas_list_length = count;
  out->nr_multi_rtt_meas_list = calloc_or_fail(count, sizeof(*out->nr_multi_rtt_meas_list));
  for (int i = 0; i < count; i++) {
    if (!decode_multi_rtt_meas_element(in->nr_Multi_RTT_MeasList_r16.list.array[i], &out->nr_multi_rtt_meas_list[i]))
      return false;
  }
  _LPP_DECODE_OPTIONAL(in->nr_NTA_Offset_r16, 0, LPP_NR_NTA_OFFSET_NTA4, out->nr_nta_offset);
  return true;
}

static bool decode_provide_ies(const LPP_ProvideLocationInformation_r9_IEs_t *ies, lpp_provide_location_information_t *out)
{
  if (ies->commonIEsProvideLocationInformation && ies->commonIEsProvideLocationInformation->locationError) {
    out->common = calloc_or_fail(1, sizeof(*out->common));
    const long *cause = &ies->commonIEsProvideLocationInformation->locationError->locationfailurecause;
    _LPP_DECODE_OPTIONAL(cause,
                         0,
                         LPP_LOCATION_FAILURE_CAUSE_PERIODIC_LOCATION_MEASUREMENTS_NOT_AVAILABLE,
                         out->common->location_error);
  }
  if (ies->ext2 && ies->ext2->nr_DL_TDOA_ProvideLocationInformation_r16) {
    out->nr_dl_tdoa = calloc_or_fail(1, sizeof(*out->nr_dl_tdoa));
    const LPP_NR_DL_TDOA_ProvideLocationInformation_r16_t *tdoa = ies->ext2->nr_DL_TDOA_ProvideLocationInformation_r16;
    if (tdoa->nr_DL_TDOA_SignalMeasurementInformation_r16) {
      out->nr_dl_tdoa->signal_measurement_information = calloc_or_fail(1, sizeof(*out->nr_dl_tdoa->signal_measurement_information));
      if (!decode_signal_measurement_information(tdoa->nr_DL_TDOA_SignalMeasurementInformation_r16,
                                                 out->nr_dl_tdoa->signal_measurement_information))
        return false;
    }
    const LPP_NR_DL_TDOA_Error_r16_t *error = tdoa->nr_DL_TDOA_Error_r16;
    if (error) {
      AssertError(error->present == LPP_NR_DL_TDOA_Error_r16_PR_targetDeviceErrorCauses_r16,
                  return false,
                  "unsupported nr-DL-TDOA-Error");
      const long *cause = &error->choice.targetDeviceErrorCauses_r16->cause_r16;
      _LPP_DECODE_OPTIONAL(cause,
                           0,
                           LPP_NR_DL_TDOA_ERROR_LOCATION_CALCULATION_ASSISTANCE_DATA_MISSING,
                           out->nr_dl_tdoa->target_device_error_cause);
    }
  }
  if (ies->ext2 && ies->ext2->nr_Multi_RTT_ProvideLocationInformation_r16) {
    out->nr_multi_rtt = calloc_or_fail(1, sizeof(*out->nr_multi_rtt));
    const LPP_NR_Multi_RTT_ProvideLocationInformation_r16_t *rtt = ies->ext2->nr_Multi_RTT_ProvideLocationInformation_r16;
    if (rtt->nr_Multi_RTT_SignalMeasurementInformation_r16) {
      out->nr_multi_rtt->signal_measurement_information =
          calloc_or_fail(1, sizeof(*out->nr_multi_rtt->signal_measurement_information));
      if (!decode_multi_rtt_signal_measurement_information(rtt->nr_Multi_RTT_SignalMeasurementInformation_r16,
                                                           out->nr_multi_rtt->signal_measurement_information))
        return false;
    }
    const LPP_NR_Multi_RTT_Error_r16_t *error = rtt->nr_Multi_RTT_Error_r16;
    if (error) {
      AssertError(error->present == LPP_NR_Multi_RTT_Error_r16_PR_targetDeviceErrorCauses_r16,
                  return false,
                  "unsupported nr-Multi-RTT-Error");
      const long *cause = &error->choice.targetDeviceErrorCauses_r16->cause_r16;
      _LPP_DECODE_OPTIONAL(cause,
                           0,
                           LPP_NR_MULTI_RTT_ERROR_UNABLE_TO_TRANSMIT_UL_SRS,
                           out->nr_multi_rtt->target_device_error_cause);
    }
  }
  return true;
}

int decode_lpp_provide_location_information(lpp_provide_location_information_t *out, const LPP_LPP_Message_t *pdu)
{
  DevAssert(out != NULL);
  memset(out, 0, sizeof(*out));
  AssertError(get_lpp_message_type(pdu) == LPP_LPP_MessageBody__c1_PR_provideLocationInformation,
              return -1,
              "not a Provide Location Information");
  if (!decode_lpp_header(&out->header, pdu))
    return -1;
  const LPP_ProvideLocationInformation_t *provide = pdu->lpp_MessageBody->choice.c1->choice.provideLocationInformation;
  AssertError(provide->criticalExtensions.present == LPP_ProvideLocationInformation__criticalExtensions_PR_c1
                  && provide->criticalExtensions.choice.c1 != NULL
                  && provide->criticalExtensions.choice.c1->present
                         == LPP_ProvideLocationInformation__criticalExtensions__c1_PR_provideLocationInformation_r9,
              return -1,
              "unsupported criticalExtensions");
  const LPP_ProvideLocationInformation_r9_IEs_t *ies = provide->criticalExtensions.choice.c1->choice.provideLocationInformation_r9;
  if (ies == NULL)
    return 0;
  if (!decode_provide_ies(ies, out)) {
    free_lpp_provide_location_information(out);
    return -1;
  }
  return 0;
}

static bool eq_ncgi(const lpp_ncgi_t *a, const lpp_ncgi_t *b)
{
  _EQ_CHECK_INT(a->plmn.mcc, b->plmn.mcc);
  _EQ_CHECK_INT(a->plmn.mnc, b->plmn.mnc);
  _EQ_CHECK_INT(a->plmn.mnc_digit_length, b->plmn.mnc_digit_length);
  _EQ_CHECK_UINT64(a->nr_cell_identity, b->nr_cell_identity);
  return true;
}

static bool eq_timing_quality(const lpp_nr_timing_quality_t *a, const lpp_nr_timing_quality_t *b)
{
  _EQ_CHECK_INT(a->value, b->value);
  _EQ_CHECK_INT(a->resolution, b->resolution);
  return true;
}

static bool eq_cell_identification(const uint16_t *pci_a,
                                   const lpp_ncgi_t *ncgi_a,
                                   const uint32_t *arfcn_a,
                                   const uint16_t *pci_b,
                                   const lpp_ncgi_t *ncgi_b,
                                   const uint32_t *arfcn_b)
{
  if ((pci_a != NULL) != (pci_b != NULL) || (ncgi_a != NULL) != (ncgi_b != NULL) || (arfcn_a != NULL) != (arfcn_b != NULL)) {
    PRINT_ERROR("%s:%d: cell identification differs\n", __FILE__, __LINE__);
    return false;
  }
  if (pci_a)
    _EQ_CHECK_INT(*pci_a, *pci_b);
  if (ncgi_a && !eq_ncgi(ncgi_a, ncgi_b))
    return false;
  if (arfcn_a)
    _EQ_CHECK_UINT32(*arfcn_a, *arfcn_b);
  return true;
}

static bool eq_additional_path_list(const lpp_nr_additional_path_t *a,
                                    int length_a,
                                    const lpp_nr_additional_path_t *b,
                                    int length_b)
{
  _EQ_CHECK_INT(length_a, length_b);
  for (int i = 0; i < length_a; i++) {
    _EQ_CHECK_INT(a[i].nr_relative_time_difference.k, b[i].nr_relative_time_difference.k);
    _EQ_CHECK_UINT32(a[i].nr_relative_time_difference.value, b[i].nr_relative_time_difference.value);
    _EQ_CHECK_OPTIONAL_PTR(&a[i], &b[i], nr_path_quality);
    if (a[i].nr_path_quality && !eq_timing_quality(a[i].nr_path_quality, b[i].nr_path_quality))
      return false;
  }
  return true;
}

static bool eq_meas_element(const lpp_nr_dl_tdoa_meas_element_t *a, const lpp_nr_dl_tdoa_meas_element_t *b)
{
  _EQ_CHECK_INT(a->dl_prs_id, b->dl_prs_id);
  if (!eq_cell_identification(a->nr_phys_cell_id,
                              a->nr_cell_global_id,
                              a->nr_arfcn,
                              b->nr_phys_cell_id,
                              b->nr_cell_global_id,
                              b->nr_arfcn))
    return false;
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_dl_prs_resource_id, _EQ_CHECK_INT);
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_dl_prs_resource_set_id, _EQ_CHECK_INT);
  const lpp_nr_time_stamp_t *ta = &a->nr_time_stamp;
  const lpp_nr_time_stamp_t *tb = &b->nr_time_stamp;
  _EQ_CHECK_INT(ta->dl_prs_id, tb->dl_prs_id);
  if (!eq_cell_identification(ta->nr_phys_cell_id,
                              ta->nr_cell_global_id,
                              ta->nr_arfcn,
                              tb->nr_phys_cell_id,
                              tb->nr_cell_global_id,
                              tb->nr_arfcn))
    return false;
  _EQ_CHECK_INT(ta->nr_sfn, tb->nr_sfn);
  _EQ_CHECK_INT(ta->nr_slot_scs, tb->nr_slot_scs);
  _EQ_CHECK_INT(ta->nr_slot, tb->nr_slot);
  _EQ_CHECK_INT(a->nr_rstd.k, b->nr_rstd.k);
  _EQ_CHECK_UINT32(a->nr_rstd.value, b->nr_rstd.value);
  if (!eq_additional_path_list(a->nr_additional_path_list,
                               a->nr_additional_path_list_length,
                               b->nr_additional_path_list,
                               b->nr_additional_path_list_length))
    return false;
  if (!eq_timing_quality(&a->nr_timing_quality, &b->nr_timing_quality))
    return false;
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_dl_prs_rsrp_result, _EQ_CHECK_INT);
  return true;
}

static bool eq_signal_measurement_information(const lpp_nr_dl_tdoa_signal_measurement_information_t *a,
                                              const lpp_nr_dl_tdoa_signal_measurement_information_t *b)
{
  const lpp_dl_prs_id_info_t *ra = &a->dl_prs_reference_info;
  const lpp_dl_prs_id_info_t *rb = &b->dl_prs_reference_info;
  _EQ_CHECK_INT(ra->dl_prs_id, rb->dl_prs_id);
  _EQ_CHECK_INT(ra->nr_dl_prs_resource_id_list_length, rb->nr_dl_prs_resource_id_list_length);
  for (int i = 0; i < ra->nr_dl_prs_resource_id_list_length; i++)
    _EQ_CHECK_INT(ra->nr_dl_prs_resource_id_list[i], rb->nr_dl_prs_resource_id_list[i]);
  _EQ_CHECK_OPTIONAL_IE(ra, rb, nr_dl_prs_resource_set_id, _EQ_CHECK_INT);
  _EQ_CHECK_INT(a->nr_dl_tdoa_meas_list_length, b->nr_dl_tdoa_meas_list_length);
  for (int i = 0; i < a->nr_dl_tdoa_meas_list_length; i++) {
    if (!eq_meas_element(&a->nr_dl_tdoa_meas_list[i], &b->nr_dl_tdoa_meas_list[i]))
      return false;
  }
  return true;
}

static bool eq_multi_rtt_meas_element(const lpp_nr_multi_rtt_meas_element_t *a, const lpp_nr_multi_rtt_meas_element_t *b)
{
  _EQ_CHECK_INT(a->dl_prs_id, b->dl_prs_id);
  if (!eq_cell_identification(a->nr_phys_cell_id,
                              a->nr_cell_global_id,
                              a->nr_arfcn,
                              b->nr_phys_cell_id,
                              b->nr_cell_global_id,
                              b->nr_arfcn))
    return false;
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_dl_prs_resource_id, _EQ_CHECK_INT);
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_dl_prs_resource_set_id, _EQ_CHECK_INT);
  _EQ_CHECK_INT(a->nr_ue_rx_tx_time_diff.k, b->nr_ue_rx_tx_time_diff.k);
  _EQ_CHECK_UINT32(a->nr_ue_rx_tx_time_diff.value, b->nr_ue_rx_tx_time_diff.value);
  if (!eq_additional_path_list(a->nr_additional_path_list,
                               a->nr_additional_path_list_length,
                               b->nr_additional_path_list,
                               b->nr_additional_path_list_length))
    return false;
  const lpp_nr_time_stamp_t *ta = &a->nr_time_stamp;
  const lpp_nr_time_stamp_t *tb = &b->nr_time_stamp;
  _EQ_CHECK_INT(ta->dl_prs_id, tb->dl_prs_id);
  if (!eq_cell_identification(ta->nr_phys_cell_id,
                              ta->nr_cell_global_id,
                              ta->nr_arfcn,
                              tb->nr_phys_cell_id,
                              tb->nr_cell_global_id,
                              tb->nr_arfcn))
    return false;
  _EQ_CHECK_INT(ta->nr_sfn, tb->nr_sfn);
  _EQ_CHECK_INT(ta->nr_slot_scs, tb->nr_slot_scs);
  _EQ_CHECK_INT(ta->nr_slot, tb->nr_slot);
  if (!eq_timing_quality(&a->nr_timing_quality, &b->nr_timing_quality))
    return false;
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_dl_prs_rsrp_result, _EQ_CHECK_INT);
  return true;
}

static bool eq_multi_rtt_signal_measurement_information(const lpp_nr_multi_rtt_signal_measurement_information_t *a,
                                                        const lpp_nr_multi_rtt_signal_measurement_information_t *b)
{
  _EQ_CHECK_INT(a->nr_multi_rtt_meas_list_length, b->nr_multi_rtt_meas_list_length);
  for (int i = 0; i < a->nr_multi_rtt_meas_list_length; i++) {
    if (!eq_multi_rtt_meas_element(&a->nr_multi_rtt_meas_list[i], &b->nr_multi_rtt_meas_list[i]))
      return false;
  }
  _EQ_CHECK_OPTIONAL_IE(a, b, nr_nta_offset, _EQ_CHECK_INT);
  return true;
}

bool eq_lpp_provide_location_information(const lpp_provide_location_information_t *a, const lpp_provide_location_information_t *b)
{
  _EQ_CHECK_OPTIONAL_PTR(a, b, common);
  if (a->common)
    _EQ_CHECK_OPTIONAL_IE(a->common, b->common, location_error, _EQ_CHECK_INT);
  _EQ_CHECK_OPTIONAL_PTR(a, b, nr_dl_tdoa);
  if (a->nr_dl_tdoa) {
    _EQ_CHECK_OPTIONAL_PTR(a->nr_dl_tdoa, b->nr_dl_tdoa, signal_measurement_information);
    if (a->nr_dl_tdoa->signal_measurement_information
        && !eq_signal_measurement_information(a->nr_dl_tdoa->signal_measurement_information,
                                              b->nr_dl_tdoa->signal_measurement_information))
      return false;
    _EQ_CHECK_OPTIONAL_IE(a->nr_dl_tdoa, b->nr_dl_tdoa, target_device_error_cause, _EQ_CHECK_INT);
  }
  _EQ_CHECK_OPTIONAL_PTR(a, b, nr_multi_rtt);
  if (a->nr_multi_rtt) {
    _EQ_CHECK_OPTIONAL_PTR(a->nr_multi_rtt, b->nr_multi_rtt, signal_measurement_information);
    if (a->nr_multi_rtt->signal_measurement_information
        && !eq_multi_rtt_signal_measurement_information(a->nr_multi_rtt->signal_measurement_information,
                                                        b->nr_multi_rtt->signal_measurement_information))
      return false;
    _EQ_CHECK_OPTIONAL_IE(a->nr_multi_rtt, b->nr_multi_rtt, target_device_error_cause, _EQ_CHECK_INT);
  }
  return eq_lpp_header(&a->header, &b->header);
}
#endif
