/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_UE_DECODER_H_
#define LPP_UE_DECODER_H_

#include "lpp_common.h"

int lpp_ue_decode_pdu(LPP_LPP_Message_t *pdu, const uint8_t *const buffer, const uint32_t length);

#endif /* LPP_UE_DECODER_H_ */
