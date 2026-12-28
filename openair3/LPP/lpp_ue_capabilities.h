/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_UE_CAPABILITIES_H_
#define LPP_UE_CAPABILITIES_H_

#include "lpp_messages_types.h"

/// Positioning method offered by the UE
typedef struct lpp_ue_method_config_s {
  bool offered;
  uint8_t pos_modes;
  lpp_max_nr_of_trp_across_freqs_pr max_trp;
  uint16_t band;
} lpp_ue_method_config_t;

typedef struct lpp_ue_config_s {
  lpp_ue_method_config_t dl_tdoa;
  lpp_ue_method_config_t multi_rtt;
} lpp_ue_config_t;

lpp_ue_config_t get_default_lpp_ue_config(void);
lpp_nr_dl_tdoa_provide_capabilities_t get_lpp_nr_dl_tdoa_capabilities(const lpp_ue_method_config_t *cfg, uint16_t ue_band);
lpp_nr_multi_rtt_provide_capabilities_t get_lpp_nr_multi_rtt_capabilities(const lpp_ue_method_config_t *cfg, uint16_t ue_band);

#endif /* LPP_UE_CAPABILITIES_H_ */
