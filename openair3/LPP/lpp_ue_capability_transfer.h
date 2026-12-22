/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_UE_CAPABILITY_TRANSFER_H_
#define LPP_UE_CAPABILITY_TRANSFER_H_

#include "lpp_common.h"

int lpp_ue_handle_request_capabilities(lpp_ue_info_t *info, const LPP_LPP_Message_t *pdu);
int decode_lpp_request_capabilities(lpp_request_capabilities_t *out, const LPP_LPP_Message_t *pdu);
void free_lpp_request_capabilities(lpp_request_capabilities_t *msg);
LPP_LPP_Message_t encode_lpp_provide_capabilities(const lpp_provide_capabilities_t *in);
void free_lpp_nr_dl_tdoa_provide_capabilities(lpp_nr_dl_tdoa_provide_capabilities_t *c);
void free_lpp_nr_multi_rtt_provide_capabilities(lpp_nr_multi_rtt_provide_capabilities_t *c);
void free_lpp_provide_capabilities(lpp_provide_capabilities_t *msg);
#ifdef ENABLE_TESTS
int decode_lpp_provide_capabilities(lpp_provide_capabilities_t *out, const LPP_LPP_Message_t *pdu);
bool eq_lpp_provide_capabilities(const lpp_provide_capabilities_t *a, const lpp_provide_capabilities_t *b);
LPP_LPP_Message_t encode_lpp_request_capabilities(const lpp_request_capabilities_t *in);
bool eq_lpp_request_capabilities(const lpp_request_capabilities_t *a, const lpp_request_capabilities_t *b);
#endif

#endif /* LPP_UE_CAPABILITY_TRANSFER_H_ */
