/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef LPP_UE_HANDLERS_H_
#define LPP_UE_HANDLERS_H_

#include "lpp_common.h"

// Handle an UPER encoded LPP message received by the UE, the response to it, if any, is stored in info
int lpp_ue_handle_message(lpp_ue_info_t *info, const uint8_t *data, uint32_t length);

#endif /* LPP_UE_HANDLERS_H_ */
