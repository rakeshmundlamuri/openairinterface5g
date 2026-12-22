/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_UE_ENCODER_H_
#define LPP_UE_ENCODER_H_

#include "lpp_common.h"

int lpp_ue_encode_pdu(LPP_LPP_Message_t *pdu, uint8_t **buffer, uint32_t *length);

#endif /* LPP_UE_ENCODER_H_ */
