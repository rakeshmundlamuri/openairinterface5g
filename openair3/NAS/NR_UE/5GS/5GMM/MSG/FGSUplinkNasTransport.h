/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

/*!
 * \brief uplink nas transport procedures
 */

#include <stdbool.h>
#include <stdint.h>
#include "MessageType.h"
#include "OctetString.h"
#include "SecurityHeaderType.h"

#ifndef FGS_UPLINK_NAS_TRANSPORT_H_
#define FGS_UPLINK_NAS_TRANSPORT_H_

/*
 * Message name: uplink nas transpaort
 * Description: The UL NAS TRANSPORT message transports message payload and associated information to the AMF. See table 8.2.10.1.1.
 * Significance: dual
 * Direction: UE to network
 */

typedef struct PayloadContainerType_tag {
  uint8_t iei: 4;
  uint8_t type: 4;
} PayloadContainerType;
typedef struct FGSPayloadContainer_tag {
  OctetString payloadcontainercontents;
} FGSPayloadContainer;

/* Payload container type values, TS 24.501 §9.11.3.40 */
#define PAYLOAD_CONTAINER_TYPE_N1_SM 0x1
#define PAYLOAD_CONTAINER_TYPE_LPP 0x3

typedef struct fgs_uplink_nas_transport_msg_tag {
  /* Mandatory fields */
  PayloadContainerType payloadcontainertype;
  FGSPayloadContainer fgspayloadcontainer;
  /* Optional fields */
  /* encoded for N1 SM information only */
  uint16_t pdusessionid;
  /* Additional information, for LPP the routing information received from the AMF */
  OctetString additional_information;
  uint8_t requesttype;
  OctetString snssai;
  OctetString dnn;
  /* Presence flags for optional fields */
  bool additional_information_present;
  bool requesttype_present;
  bool snssai_present;
  bool dnn_present;
} fgs_uplink_nas_transport_msg;

int encode_fgs_uplink_nas_transport(const fgs_uplink_nas_transport_msg *fgs_security_mode_comp, uint8_t *buffer, uint32_t len);

#endif /* ! defined(FGS_UPLINK_NAS_TRANSPORT_H_) */
