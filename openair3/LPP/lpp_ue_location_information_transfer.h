/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_UE_LOCATION_INFORMATION_TRANSFER_H_
#define LPP_UE_LOCATION_INFORMATION_TRANSFER_H_

#include "lpp_common.h"

int lpp_ue_handle_request_location_information(lpp_ue_info_t *info, const LPP_LPP_Message_t *pdu);
LPP_LPP_Message_t encode_lpp_provide_location_information(const lpp_provide_location_information_t *in);
void free_lpp_provide_location_information(lpp_provide_location_information_t *msg);
int decode_lpp_request_location_information(lpp_request_location_information_t *out, const LPP_LPP_Message_t *pdu);
void free_lpp_request_location_information(lpp_request_location_information_t *msg);
#ifdef ENABLE_TESTS
int decode_lpp_provide_location_information(lpp_provide_location_information_t *out, const LPP_LPP_Message_t *pdu);
bool eq_lpp_provide_location_information(const lpp_provide_location_information_t *a, const lpp_provide_location_information_t *b);
LPP_LPP_Message_t encode_lpp_request_location_information(const lpp_request_location_information_t *in);
bool eq_lpp_request_location_information(const lpp_request_location_information_t *a, const lpp_request_location_information_t *b);
#endif

#endif /* LPP_UE_LOCATION_INFORMATION_TRANSFER_H_ */
