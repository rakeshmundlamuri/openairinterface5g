/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_ue_location_information_transfer.h"
#include <string.h>
#include "common/utils/assertions.h"
#include "common/utils/oai_asn1.h"
#include "common/utils/utils.h"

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
  free_lpp_request_location_information(&req);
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
#endif
