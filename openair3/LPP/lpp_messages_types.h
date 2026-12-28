/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_MESSAGES_TYPES_H_
#define LPP_MESSAGES_TYPES_H_

#include <stdbool.h>
#include <stdint.h>
#include "common/5g_platform_types.h"

#define LPP_POS_MODE_STANDALONE 0x1
#define LPP_POS_MODE_UE_BASED 0x2
#define LPP_POS_MODE_UE_ASSISTED 0x4

typedef enum { LPP_INITIATOR_LOCATION_SERVER, LPP_INITIATOR_TARGET_DEVICE } lpp_initiator_t;

/// LPP-Message header
typedef struct {
  // Transaction initiator
  lpp_initiator_t initiator;
  // Transaction number
  uint8_t transaction_number;
  // Last message of the transaction
  bool end_transaction;
  // Sequence number, NULL if absent
  uint8_t *sequence_number;
  // Acknowledgement requested
  bool ack_requested;
  // Acknowledged sequence number, NULL if absent
  uint8_t *ack_indicator;
} lpp_header_t;

/// RequestCapabilities
typedef struct {
  lpp_header_t header;
  // NR DL-TDOA capabilities requested
  bool nr_dl_tdoa;
  // NR Multi-RTT capabilities requested
  bool nr_multi_rtt;
} lpp_request_capabilities_t;

typedef enum lpp_max_nr_of_trp_across_freqs_e {
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N4,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N6,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N12,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N16,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N32,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N64,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N128,
  LPP_MAX_NR_OF_TRP_ACROSS_FREQS_N256
} lpp_max_nr_of_trp_across_freqs_pr;

typedef enum lpp_max_nr_of_dl_prs_resources_per_resource_set_e {
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N1,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N2,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N4,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N8,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N16,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N32,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_RESOURCE_SET_N64
} lpp_max_nr_of_dl_prs_resources_per_resource_set_pr;

typedef enum lpp_max_nr_of_dl_prs_resources_per_positioning_frequencylayer_e {
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N6,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N24,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N32,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N64,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N96,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N128,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N256,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N512,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_PER_POSITIONING_FREQUENCYLAYER_N1024
} lpp_max_nr_of_dl_prs_resources_per_positioning_frequencylayer_pr;

typedef enum lpp_fr1_only_e {
  LPP_FR1_ONLY_N6,
  LPP_FR1_ONLY_N24,
  LPP_FR1_ONLY_N64,
  LPP_FR1_ONLY_N128,
  LPP_FR1_ONLY_N192,
  LPP_FR1_ONLY_N256,
  LPP_FR1_ONLY_N512,
  LPP_FR1_ONLY_N1024,
  LPP_FR1_ONLY_N2048
} lpp_fr1_only_pr;

typedef enum lpp_fr2_only_e {
  LPP_FR2_ONLY_N24,
  LPP_FR2_ONLY_N64,
  LPP_FR2_ONLY_N96,
  LPP_FR2_ONLY_N128,
  LPP_FR2_ONLY_N192,
  LPP_FR2_ONLY_N256,
  LPP_FR2_ONLY_N512,
  LPP_FR2_ONLY_N1024,
  LPP_FR2_ONLY_N2048
} lpp_fr2_only_pr;

typedef enum lpp_fr1_of_fr1_fr2_mix_e {
  LPP_FR1_OF_FR1_FR2_MIX_N6,
  LPP_FR1_OF_FR1_FR2_MIX_N24,
  LPP_FR1_OF_FR1_FR2_MIX_N64,
  LPP_FR1_OF_FR1_FR2_MIX_N96,
  LPP_FR1_OF_FR1_FR2_MIX_N128,
  LPP_FR1_OF_FR1_FR2_MIX_N192,
  LPP_FR1_OF_FR1_FR2_MIX_N256,
  LPP_FR1_OF_FR1_FR2_MIX_N512,
  LPP_FR1_OF_FR1_FR2_MIX_N1024,
  LPP_FR1_OF_FR1_FR2_MIX_N2048
} lpp_fr1_of_fr1_fr2_mix_pr;

typedef enum lpp_supported_bandwidth_prs_fr1_e {
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ5,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ10,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ20,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ40,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ50,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ80,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR1_MHZ100
} lpp_supported_bandwidth_prs_fr1_pr;

typedef enum lpp_supported_bandwidth_prs_fr2_e {
  LPP_SUPPORTED_BANDWIDTH_PRS_FR2_MHZ50,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR2_MHZ100,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR2_MHZ200,
  LPP_SUPPORTED_BANDWIDTH_PRS_FR2_MHZ400
} lpp_supported_bandwidth_prs_fr2_pr;

typedef enum lpp_dl_prs_buffer_type_e { LPP_DL_PRS_BUFFER_TYPE_TYPE1, LPP_DL_PRS_BUFFER_TYPE_TYPE2 } lpp_dl_prs_buffer_type_pr;

typedef enum lpp_duration_of_prs_processing_symbols_e {
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_NDOT125,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_NDOT25,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_NDOT5,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N1,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N2,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N4,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N6,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N8,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N12,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N16,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N20,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N25,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N30,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N32,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N35,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N40,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N45,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_N50
} lpp_duration_of_prs_processing_symbols_pr;

typedef enum lpp_duration_of_prs_processing_symbols_in_every_tms_e {
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N8,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N16,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N20,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N30,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N40,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N80,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N160,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N320,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N640,
  LPP_DURATION_OF_PRS_PROCESSING_SYMBOLS_IN_EVERY_TMS_N1280
} lpp_duration_of_prs_processing_symbols_in_every_tms_pr;

typedef enum lpp_max_num_of_dl_prs_res_processed_per_slot_e {
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N1,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N2,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N4,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N8,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N16,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N24,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N32,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N48,
  LPP_MAX_NUM_OF_DL_PRS_RES_PROCESSED_PER_SLOT_N64
} lpp_max_num_of_dl_prs_res_processed_per_slot_pr;

typedef enum lpp_max_number_path_loss_estimate_per_serving_e {
  LPP_MAX_NUMBER_PATH_LOSS_ESTIMATE_PER_SERVING_N1,
  LPP_MAX_NUMBER_PATH_LOSS_ESTIMATE_PER_SERVING_N4,
  LPP_MAX_NUMBER_PATH_LOSS_ESTIMATE_PER_SERVING_N8,
  LPP_MAX_NUMBER_PATH_LOSS_ESTIMATE_PER_SERVING_N16
} lpp_max_number_path_loss_estimate_per_serving_pr;

typedef enum lpp_max_number_srs_pos_resource_sets_per_bwp_e {
  LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N1,
  LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N2,
  LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N4,
  LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N8,
  LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N12,
  LPP_MAX_NUMBER_SRS_POS_RESOURCE_SETS_PER_BWP_N16
} lpp_max_number_srs_pos_resource_sets_per_bwp_pr;

typedef enum lpp_max_number_srs_pos_resources_per_bwp_e {
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N1,
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N2,
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N4,
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N8,
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N16,
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N32,
  LPP_MAX_NUMBER_SRS_POS_RESOURCES_PER_BWP_N64
} lpp_max_number_srs_pos_resources_per_bwp_pr;

typedef enum lpp_max_number_srs_pos_path_loss_estimate_all_serving_cells_e {
  LPP_MAX_NUMBER_SRS_POS_PATH_LOSS_ESTIMATE_ALL_SERVING_CELLS_N1,
  LPP_MAX_NUMBER_SRS_POS_PATH_LOSS_ESTIMATE_ALL_SERVING_CELLS_N4,
  LPP_MAX_NUMBER_SRS_POS_PATH_LOSS_ESTIMATE_ALL_SERVING_CELLS_N8,
  LPP_MAX_NUMBER_SRS_POS_PATH_LOSS_ESTIMATE_ALL_SERVING_CELLS_N16
} lpp_max_number_srs_pos_path_loss_estimate_all_serving_cells_pr;

typedef enum lpp_max_number_srs_pos_spatial_relations_all_serving_cells_e {
  LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N0,
  LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N1,
  LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N2,
  LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N4,
  LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N8,
  LPP_MAX_NUMBER_SRS_POS_SPATIAL_RELATIONS_ALL_SERVING_CELLS_N16
} lpp_max_number_srs_pos_spatial_relations_all_serving_cells_pr;

/// DL-PRS-ResourcesCapabilityPerBand-r16
typedef struct lpp_dl_prs_resources_capability_per_band_s {
  uint16_t freq_band_indicator_nr;
  lpp_max_nr_of_dl_prs_resources_per_resource_set_pr max_nr_of_dl_prs_resources_per_resource_set;
  lpp_max_nr_of_dl_prs_resources_per_positioning_frequencylayer_pr max_nr_of_dl_prs_resources_per_positioning_frequencylayer;
} lpp_dl_prs_resources_capability_per_band_t;

typedef struct lpp_fr1_fr2_mix_s {
  lpp_fr1_of_fr1_fr2_mix_pr fr1;
  lpp_fr2_only_pr fr2;
} lpp_fr1_fr2_mix_t;

typedef union lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_c {
  lpp_fr1_only_pr fr1_only;
  lpp_fr2_only_pr fr2_only;
  lpp_fr1_fr2_mix_t fr1_fr2_mix;
} lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_u;

typedef enum lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_e {
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_NOTHING,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_ONLY,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR2_ONLY,
  LPP_MAX_NR_OF_DL_PRS_RESOURCES_ACROSS_ALL_FL_TRP_RESOURCE_SET_PR_FR1_FR2_MIX
} lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_pr;

typedef struct lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_s {
  lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_pr present;
  lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_u choice;
} lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t;

/// DL-PRS-ResourcesBandCombination-r16
typedef struct lpp_dl_prs_resources_band_combination_s {
  uint8_t band_list_length;
  uint16_t *freq_band_indicator_nr;
  lpp_max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set_t max_nr_of_dl_prs_resources_across_all_fl_trp_resource_set;
} lpp_dl_prs_resources_band_combination_t;

/// NR-DL-PRS-ResourcesCapability-r16
typedef struct lpp_nr_dl_prs_resources_capability_s {
  uint8_t max_nr_of_dl_prs_resource_set_per_trp_per_frequency_layer;
  lpp_max_nr_of_trp_across_freqs_pr max_nr_of_trp_across_freqs;
  uint8_t max_nr_of_pos_layer;
  uint16_t dl_prs_resources_capability_band_list_length;
  lpp_dl_prs_resources_capability_per_band_t *dl_prs_resources_capability_per_band;
  uint16_t dl_prs_resources_band_combination_list_length;
  lpp_dl_prs_resources_band_combination_t *dl_prs_resources_band_combination;
} lpp_nr_dl_prs_resources_capability_t;

/// NR-DL-TDOA-MeasurementCapability-r16
typedef struct lpp_nr_dl_tdoa_measurement_capability_s {
  uint8_t dl_rstd_measurement_per_pair_of_trp_fr1;
  uint8_t dl_rstd_measurement_per_pair_of_trp_fr2;
  bool support_of_dl_prs_rsrp_meas_fr1;
  bool support_of_dl_prs_rsrp_meas_fr2;
} lpp_nr_dl_tdoa_measurement_capability_t;

/// DL-PRS-QCL-ProcessingCapabilityPerBand-r16
typedef struct lpp_dl_prs_qcl_processing_capability_per_band_s {
  uint16_t freq_band_indicator_nr;
  bool ssb_from_neigh_cell_as_qcl;
  bool prs_from_serv_neigh_cell_as_qcl;
} lpp_dl_prs_qcl_processing_capability_per_band_t;

/// NR-DL-PRS-QCL-ProcessingCapability-r16
typedef struct lpp_nr_dl_prs_qcl_processing_capability_s {
  uint16_t dl_prs_qcl_processing_capability_band_list_length;
  lpp_dl_prs_qcl_processing_capability_per_band_t *dl_prs_qcl_processing_capability_per_band;
} lpp_nr_dl_prs_qcl_processing_capability_t;

typedef union lpp_supported_bandwidth_prs_c {
  lpp_supported_bandwidth_prs_fr1_pr fr1;
  lpp_supported_bandwidth_prs_fr2_pr fr2;
} lpp_supported_bandwidth_prs_u;

typedef enum lpp_supported_bandwidth_prs_e {
  LPP_SUPPORTED_BANDWIDTH_PRS_PR_NOTHING,
  LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR1,
  LPP_SUPPORTED_BANDWIDTH_PRS_PR_FR2
} lpp_supported_bandwidth_prs_pr;

typedef struct lpp_supported_bandwidth_prs_s {
  lpp_supported_bandwidth_prs_pr present;
  lpp_supported_bandwidth_prs_u choice;
} lpp_supported_bandwidth_prs_t;

typedef struct lpp_duration_of_prs_processing_s {
  lpp_duration_of_prs_processing_symbols_pr duration_of_prs_processing_symbols;
  lpp_duration_of_prs_processing_symbols_in_every_tms_pr duration_of_prs_processing_symbols_in_every_tms;
} lpp_duration_of_prs_processing_t;

typedef struct lpp_max_num_of_dl_prs_res_processed_per_slot_s {
  lpp_max_num_of_dl_prs_res_processed_per_slot_pr *scs15;
  lpp_max_num_of_dl_prs_res_processed_per_slot_pr *scs30;
  lpp_max_num_of_dl_prs_res_processed_per_slot_pr *scs60;
  lpp_max_num_of_dl_prs_res_processed_per_slot_pr *scs120;
} lpp_max_num_of_dl_prs_res_processed_per_slot_t;

/// PRS-ProcessingCapabilityPerBand-r16
typedef struct lpp_prs_processing_capability_per_band_s {
  uint16_t freq_band_indicator_nr;
  lpp_supported_bandwidth_prs_t supported_bandwidth_prs;
  lpp_dl_prs_buffer_type_pr dl_prs_buffer_type;
  lpp_duration_of_prs_processing_t duration_of_prs_processing;
  lpp_max_num_of_dl_prs_res_processed_per_slot_t max_num_of_dl_prs_res_processed_per_slot;
} lpp_prs_processing_capability_per_band_t;

/// NR-DL-PRS-ProcessingCapability-r16
typedef struct lpp_nr_dl_prs_processing_capability_s {
  uint16_t prs_processing_capability_band_list_length;
  lpp_prs_processing_capability_per_band_t *prs_processing_capability_per_band;
  uint8_t max_supported_freq_layers;
  bool simul_lte_nr_prs;
} lpp_nr_dl_prs_processing_capability_t;

/// NR-DL-TDOA-ProvideCapabilities-r16
typedef struct lpp_nr_dl_tdoa_provide_capabilities_s {
  uint8_t nr_dl_tdoa_mode;
  lpp_nr_dl_prs_resources_capability_t nr_dl_tdoa_prs_capability;
  lpp_nr_dl_tdoa_measurement_capability_t nr_dl_tdoa_measurement_capability;
  lpp_nr_dl_prs_qcl_processing_capability_t nr_dl_prs_qcl_processing_capability;
  lpp_nr_dl_prs_processing_capability_t nr_dl_prs_processing_capability;
  bool additional_paths_report;
  uint8_t *periodical_reporting;
} lpp_nr_dl_tdoa_provide_capabilities_t;

/// NR-Multi-RTT-MeasurementCapability-r16
typedef struct lpp_nr_multi_rtt_measurement_capability_s {
  uint8_t *max_nr_of_rx_tx_meas_fr1;
  uint8_t *max_nr_of_rx_tx_meas_fr2;
  bool support_of_rsrp_meas_fr1;
  bool support_of_rsrp_meas_fr2;
  bool srs_assoc_prs_multi_layers_fr1;
  bool srs_assoc_prs_multi_layers_fr2;
} lpp_nr_multi_rtt_measurement_capability_t;

/// OLPC-SRS-Pos-r16
typedef struct lpp_olpc_srs_pos_s {
  bool olpc_srs_pos_based_on_prs_serving;
  bool olpc_srs_pos_based_on_ssb_neigh;
  bool olpc_srs_pos_based_on_prs_neigh;
  lpp_max_number_path_loss_estimate_per_serving_pr *max_number_path_loss_estimate_per_serving;
} lpp_olpc_srs_pos_t;

/// SpatialRelationsSRS-Pos-r16
typedef struct lpp_spatial_relations_srs_pos_s {
  bool spatial_relation_srs_pos_based_on_ssb_serving;
  bool spatial_relation_srs_pos_based_on_csi_rs_serving;
  bool spatial_relation_srs_pos_based_on_prs_serving;
  bool spatial_relation_srs_pos_based_on_srs;
  bool spatial_relation_srs_pos_based_on_ssb_neigh;
  bool spatial_relation_srs_pos_based_on_prs_neigh;
} lpp_spatial_relations_srs_pos_t;

/// SRS-CapabilityPerBand-r16
typedef struct lpp_srs_capability_per_band_s {
  uint16_t freq_band_indicator_nr;
  lpp_olpc_srs_pos_t *olpc_srs_pos;
  lpp_spatial_relations_srs_pos_t *spatial_relations_srs_pos;
} lpp_srs_capability_per_band_t;

/// SRS-PosResourcesPerBand-r16
typedef struct lpp_srs_pos_resources_per_band_s {
  uint16_t freq_band_indicator_nr;
  lpp_max_number_srs_pos_resource_sets_per_bwp_pr max_number_srs_pos_resource_sets_per_bwp;
  lpp_max_number_srs_pos_resources_per_bwp_pr max_number_srs_pos_resources_per_bwp;
  lpp_max_number_srs_pos_resources_per_bwp_pr max_number_periodic_srs_pos_resources_per_bwp;
  lpp_max_number_srs_pos_resources_per_bwp_pr *max_number_ap_srs_pos_resources_per_bwp;
  lpp_max_number_srs_pos_resources_per_bwp_pr *max_number_sp_srs_pos_resources_per_bwp;
} lpp_srs_pos_resources_per_band_t;

/// NR-UL-SRS-Capability-r16
typedef struct lpp_nr_ul_srs_capability_s {
  uint16_t srs_capability_band_list_length;
  lpp_srs_capability_per_band_t *srs_capability_per_band;
  uint16_t srs_pos_resource_config_ca_band_list_length;
  lpp_srs_pos_resources_per_band_t *srs_pos_resources_per_band;
  lpp_max_number_srs_pos_path_loss_estimate_all_serving_cells_pr *max_number_srs_pos_path_loss_estimate_all_serving_cells;
  lpp_max_number_srs_pos_spatial_relations_all_serving_cells_pr *max_number_srs_pos_spatial_relations_all_serving_cells;
} lpp_nr_ul_srs_capability_t;

/// NR-Multi-RTT-ProvideCapabilities-r16
typedef struct lpp_nr_multi_rtt_provide_capabilities_s {
  lpp_nr_dl_prs_resources_capability_t nr_multi_rtt_prs_capability;
  lpp_nr_multi_rtt_measurement_capability_t nr_multi_rtt_measurement_capability;
  lpp_nr_dl_prs_qcl_processing_capability_t nr_dl_prs_qcl_processing_capability;
  lpp_nr_dl_prs_processing_capability_t nr_dl_prs_processing_capability;
  lpp_nr_ul_srs_capability_t nr_ul_srs_capability;
  bool additional_paths_report;
  bool periodical_reporting;
} lpp_nr_multi_rtt_provide_capabilities_t;

/// ProvideCapabilities
typedef struct lpp_provide_capabilities_s {
  lpp_header_t header;
  lpp_nr_dl_tdoa_provide_capabilities_t *nr_dl_tdoa_provide_capabilities;
  lpp_nr_multi_rtt_provide_capabilities_t *nr_multi_rtt_provide_capabilities;
} lpp_provide_capabilities_t;

/// LocationInformationType
typedef enum lpp_location_information_type_e {
  LPP_LOCATION_INFORMATION_TYPE_LOCATION_ESTIMATE_REQUIRED,
  LPP_LOCATION_INFORMATION_TYPE_LOCATION_MEASUREMENTS_REQUIRED,
  LPP_LOCATION_INFORMATION_TYPE_LOCATION_ESTIMATE_PREFERRED,
  LPP_LOCATION_INFORMATION_TYPE_LOCATION_MEASUREMENTS_PREFERRED
} lpp_location_information_type_pr;

typedef enum lpp_reporting_amount_e {
  LPP_REPORTING_AMOUNT_RA1,
  LPP_REPORTING_AMOUNT_RA2,
  LPP_REPORTING_AMOUNT_RA4,
  LPP_REPORTING_AMOUNT_RA8,
  LPP_REPORTING_AMOUNT_RA16,
  LPP_REPORTING_AMOUNT_RA32,
  LPP_REPORTING_AMOUNT_RA64,
  LPP_REPORTING_AMOUNT_RA_INFINITY
} lpp_reporting_amount_pr;

typedef enum lpp_reporting_interval_e {
  LPP_REPORTING_INTERVAL_NO_PERIODICAL_REPORTING,
  LPP_REPORTING_INTERVAL_RI0_25,
  LPP_REPORTING_INTERVAL_RI0_5,
  LPP_REPORTING_INTERVAL_RI1,
  LPP_REPORTING_INTERVAL_RI2,
  LPP_REPORTING_INTERVAL_RI4,
  LPP_REPORTING_INTERVAL_RI8,
  LPP_REPORTING_INTERVAL_RI16,
  LPP_REPORTING_INTERVAL_RI32,
  LPP_REPORTING_INTERVAL_RI64
} lpp_reporting_interval_pr;

typedef enum lpp_environment_e {
  LPP_ENVIRONMENT_BAD_AREA,
  LPP_ENVIRONMENT_NOT_BAD_AREA,
  LPP_ENVIRONMENT_MIXED_AREA
} lpp_environment_pr;

/// TriggeredReportingCriteria
typedef struct lpp_triggered_reporting_criteria_s {
  bool cell_change;
  uint8_t reporting_duration;
} lpp_triggered_reporting_criteria_t;

/// PeriodicalReportingCriteria
typedef struct lpp_periodical_reporting_criteria_s {
  lpp_reporting_amount_pr reporting_amount;
  lpp_reporting_interval_pr reporting_interval;
} lpp_periodical_reporting_criteria_t;

/// HorizontalAccuracy
typedef struct lpp_horizontal_accuracy_s {
  uint8_t accuracy;
  uint8_t confidence;
} lpp_horizontal_accuracy_t;

/// QoS
typedef struct lpp_qos_s {
  lpp_horizontal_accuracy_t *horizontal_accuracy;
  bool vertical_coordinate_request;
  uint8_t *response_time;
  bool velocity_request;
} lpp_qos_t;

/// CommonIEsRequestLocationInformation
typedef struct lpp_common_ies_request_location_information_s {
  lpp_location_information_type_pr location_information_type;
  lpp_triggered_reporting_criteria_t *triggered_reporting;
  lpp_periodical_reporting_criteria_t *periodical_reporting;
  lpp_qos_t *qos;
  lpp_environment_pr *environment;
} lpp_common_ies_request_location_information_t;

/// NR-DL-TDOA-ReportConfig-r16
typedef struct lpp_nr_dl_tdoa_report_config_s {
  uint8_t *max_dl_prs_rstd_measurements_per_trp_pair;
  uint8_t *timing_reporting_granularity_factor;
} lpp_nr_dl_tdoa_report_config_t;

/// NR-DL-TDOA-RequestLocationInformation-r16
typedef struct lpp_nr_dl_tdoa_request_location_information_s {
  bool nr_dl_prs_rstd_measurement_info_request;
  bool prs_rsrp_requested;
  bool nr_assistance_availability;
  lpp_nr_dl_tdoa_report_config_t *report_config;
  bool additional_paths_requested;
} lpp_nr_dl_tdoa_request_location_information_t;

/// NR-Multi-RTT-ReportConfig-r16
typedef struct lpp_nr_multi_rtt_report_config_s {
  uint8_t *max_dl_prs_rx_tx_time_diff_meas_per_trp;
  uint8_t *timing_reporting_granularity_factor;
} lpp_nr_multi_rtt_report_config_t;

/// NR-Multi-RTT-RequestLocationInformation-r16
typedef struct lpp_nr_multi_rtt_request_location_information_s {
  bool nr_ue_rx_tx_time_diff_measurement_info_request;
  bool prs_rsrp_requested;
  bool nr_assistance_availability;
  lpp_nr_multi_rtt_report_config_t report_config;
  bool additional_paths_requested;
} lpp_nr_multi_rtt_request_location_information_t;

/// RequestLocationInformation
typedef struct lpp_request_location_information_s {
  lpp_header_t header;
  lpp_common_ies_request_location_information_t *common;
  lpp_nr_dl_tdoa_request_location_information_t *nr_dl_tdoa;
  lpp_nr_multi_rtt_request_location_information_t *nr_multi_rtt;
} lpp_request_location_information_t;

typedef enum lpp_location_failure_cause_e {
  LPP_LOCATION_FAILURE_CAUSE_UNDEFINED,
  LPP_LOCATION_FAILURE_CAUSE_REQUESTED_METHOD_NOT_SUPPORTED,
  LPP_LOCATION_FAILURE_CAUSE_POSITION_METHOD_FAILURE,
  LPP_LOCATION_FAILURE_CAUSE_PERIODIC_LOCATION_MEASUREMENTS_NOT_AVAILABLE
} lpp_location_failure_cause_pr;

typedef enum lpp_nr_dl_tdoa_target_device_error_cause_e {
  LPP_NR_DL_TDOA_ERROR_UNDEFINED,
  LPP_NR_DL_TDOA_ERROR_ASSISTANCE_DATA_MISSING,
  LPP_NR_DL_TDOA_ERROR_UNABLE_TO_MEASURE_ANY_TRP,
  LPP_NR_DL_TDOA_ERROR_ATTEMPTED_BUT_UNABLE_TO_MEASURE_SOME_NEIGHBOUR_TRPS,
  LPP_NR_DL_TDOA_ERROR_NOT_ENOUGH_SIGNALS_FOR_UE_BASED_DL_TDOA,
  LPP_NR_DL_TDOA_ERROR_LOCATION_CALCULATION_ASSISTANCE_DATA_MISSING
} lpp_nr_dl_tdoa_target_device_error_cause_pr;

typedef enum lpp_nr_multi_rtt_target_device_error_cause_e {
  LPP_NR_MULTI_RTT_ERROR_UNDEFINED,
  LPP_NR_MULTI_RTT_ERROR_DL_ASSISTANCE_DATA_MISSING,
  LPP_NR_MULTI_RTT_ERROR_UNABLE_TO_MEASURE_ANY_TRP,
  LPP_NR_MULTI_RTT_ERROR_ATTEMPTED_BUT_UNABLE_TO_MEASURE_SOME_NEIGHBOUR_TRPS,
  LPP_NR_MULTI_RTT_ERROR_UL_SRS_CONFIGURATION_MISSING,
  LPP_NR_MULTI_RTT_ERROR_UNABLE_TO_TRANSMIT_UL_SRS
} lpp_nr_multi_rtt_target_device_error_cause_pr;

typedef enum lpp_nr_timing_quality_resolution_e {
  LPP_NR_TIMING_QUALITY_RESOLUTION_MDOT1,
  LPP_NR_TIMING_QUALITY_RESOLUTION_M1,
  LPP_NR_TIMING_QUALITY_RESOLUTION_M10,
  LPP_NR_TIMING_QUALITY_RESOLUTION_M30
} lpp_nr_timing_quality_resolution_pr;

typedef enum lpp_nr_slot_e {
  LPP_NR_SLOT_PR_SCS15,
  LPP_NR_SLOT_PR_SCS30,
  LPP_NR_SLOT_PR_SCS60,
  LPP_NR_SLOT_PR_SCS120
} lpp_nr_slot_pr;

/// NCGI-r15
typedef struct lpp_ncgi_s {
  plmn_id_t plmn;
  uint64_t nr_cell_identity;
} lpp_ncgi_t;

/// NR-TimingQuality-r16
typedef struct lpp_nr_timing_quality_s {
  uint8_t value;
  lpp_nr_timing_quality_resolution_pr resolution;
} lpp_nr_timing_quality_t;

typedef struct lpp_nr_k_value_s {
  uint8_t k;
  uint32_t value;
} lpp_nr_k_value_t;

/// NR-TimeStamp-r16
typedef struct lpp_nr_time_stamp_s {
  uint8_t dl_prs_id;
  uint16_t *nr_phys_cell_id;
  lpp_ncgi_t *nr_cell_global_id;
  uint32_t *nr_arfcn;
  uint16_t nr_sfn;
  lpp_nr_slot_pr nr_slot_scs;
  uint8_t nr_slot;
} lpp_nr_time_stamp_t;

/// NR-AdditionalPath-r16
typedef struct lpp_nr_additional_path_s {
  lpp_nr_k_value_t nr_relative_time_difference;
  lpp_nr_timing_quality_t *nr_path_quality;
} lpp_nr_additional_path_t;

/// DL-PRS-ID-Info-r16
typedef struct lpp_dl_prs_id_info_s {
  uint8_t dl_prs_id;
  uint8_t nr_dl_prs_resource_id_list_length;
  uint8_t *nr_dl_prs_resource_id_list;
  uint8_t *nr_dl_prs_resource_set_id;
} lpp_dl_prs_id_info_t;

/// NR-DL-TDOA-MeasElement-r16
typedef struct lpp_nr_dl_tdoa_meas_element_s {
  uint8_t dl_prs_id;
  uint16_t *nr_phys_cell_id;
  lpp_ncgi_t *nr_cell_global_id;
  uint32_t *nr_arfcn;
  uint8_t *nr_dl_prs_resource_id;
  uint8_t *nr_dl_prs_resource_set_id;
  lpp_nr_time_stamp_t nr_time_stamp;
  lpp_nr_k_value_t nr_rstd;
  uint8_t nr_additional_path_list_length;
  lpp_nr_additional_path_t *nr_additional_path_list;
  lpp_nr_timing_quality_t nr_timing_quality;
  uint8_t *nr_dl_prs_rsrp_result;
} lpp_nr_dl_tdoa_meas_element_t;

/// NR-DL-TDOA-SignalMeasurementInformation-r16
typedef struct lpp_nr_dl_tdoa_signal_measurement_information_s {
  lpp_dl_prs_id_info_t dl_prs_reference_info;
  uint16_t nr_dl_tdoa_meas_list_length;
  lpp_nr_dl_tdoa_meas_element_t *nr_dl_tdoa_meas_list;
} lpp_nr_dl_tdoa_signal_measurement_information_t;

typedef enum lpp_nr_nta_offset_e {
  LPP_NR_NTA_OFFSET_NTA1,
  LPP_NR_NTA_OFFSET_NTA2,
  LPP_NR_NTA_OFFSET_NTA3,
  LPP_NR_NTA_OFFSET_NTA4
} lpp_nr_nta_offset_pr;

/// NR-Multi-RTT-MeasElement-r16
typedef struct lpp_nr_multi_rtt_meas_element_s {
  uint8_t dl_prs_id;
  uint16_t *nr_phys_cell_id;
  lpp_ncgi_t *nr_cell_global_id;
  uint32_t *nr_arfcn;
  uint8_t *nr_dl_prs_resource_id;
  uint8_t *nr_dl_prs_resource_set_id;
  lpp_nr_k_value_t nr_ue_rx_tx_time_diff;
  uint8_t nr_additional_path_list_length;
  lpp_nr_additional_path_t *nr_additional_path_list;
  lpp_nr_time_stamp_t nr_time_stamp;
  lpp_nr_timing_quality_t nr_timing_quality;
  uint8_t *nr_dl_prs_rsrp_result;
} lpp_nr_multi_rtt_meas_element_t;

/// NR-Multi-RTT-SignalMeasurementInformation-r16
typedef struct lpp_nr_multi_rtt_signal_measurement_information_s {
  uint16_t nr_multi_rtt_meas_list_length;
  lpp_nr_multi_rtt_meas_element_t *nr_multi_rtt_meas_list;
  lpp_nr_nta_offset_pr *nr_nta_offset;
} lpp_nr_multi_rtt_signal_measurement_information_t;

/// CommonIEsProvideLocationInformation
typedef struct lpp_common_ies_provide_location_information_s {
  lpp_location_failure_cause_pr *location_error;
} lpp_common_ies_provide_location_information_t;

/// NR-DL-TDOA-ProvideLocationInformation-r16
typedef struct lpp_nr_dl_tdoa_provide_location_information_s {
  lpp_nr_dl_tdoa_signal_measurement_information_t *signal_measurement_information;
  lpp_nr_dl_tdoa_target_device_error_cause_pr *target_device_error_cause;
} lpp_nr_dl_tdoa_provide_location_information_t;

/// NR-Multi-RTT-ProvideLocationInformation-r16
typedef struct lpp_nr_multi_rtt_provide_location_information_s {
  lpp_nr_multi_rtt_signal_measurement_information_t *signal_measurement_information;
  lpp_nr_multi_rtt_target_device_error_cause_pr *target_device_error_cause;
} lpp_nr_multi_rtt_provide_location_information_t;

/// ProvideLocationInformation
typedef struct lpp_provide_location_information_s {
  lpp_header_t header;
  lpp_common_ies_provide_location_information_t *common;
  lpp_nr_dl_tdoa_provide_location_information_t *nr_dl_tdoa;
  lpp_nr_multi_rtt_provide_location_information_t *nr_multi_rtt;
} lpp_provide_location_information_t;

#endif /* LPP_MESSAGES_TYPES_H_ */
