/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#include "lpp_common.h"
#include <stdlib.h>
#include <string.h>
#include "common/utils/assertions.h"
#include "common/utils/oai_asn1.h"

bool decode_lpp_header(lpp_header_t *out, const LPP_LPP_Message_t *pdu)
{
  DevAssert(out != NULL);
  memset(out, 0, sizeof(*out));
  AssertError(pdu->transactionID != NULL, return false, "LPP message without transaction\n");
  out->initiator = pdu->transactionID->initiator;
  out->transaction_number = pdu->transactionID->transactionNumber;
  out->end_transaction = pdu->endTransaction;
  _LPP_DECODE_OPTIONAL(pdu->sequenceNumber, 0, 255, out->sequence_number);
  if (pdu->acknowledgement) {
    out->ack_requested = pdu->acknowledgement->ackRequested;
    _LPP_DECODE_OPTIONAL(pdu->acknowledgement->ackIndicator, 0, 255, out->ack_indicator);
  }
  return true;
}

LPP_LPP_Message_t encode_lpp_header(const lpp_header_t *header, LPP_LPP_MessageBody__c1_PR type)
{
  LPP_LPP_Message_t out = {0};
  asn1cCalloc(out.transactionID, tid);
  tid->initiator = header->initiator;
  tid->transactionNumber = header->transaction_number;
  out.endTransaction = header->end_transaction;
  if (header->sequence_number) {
    asn1cCalloc(out.sequenceNumber, seq);
    *seq = *header->sequence_number;
  }
  asn1cCalloc(out.acknowledgement, ack);
  ack->ackRequested = header->ack_requested;
  if (header->ack_indicator) {
    asn1cCalloc(ack->ackIndicator, indicator);
    *indicator = *header->ack_indicator;
  }
  asn1cCalloc(out.lpp_MessageBody, body);
  body->present = LPP_LPP_MessageBody_PR_c1;
  asn1cCalloc(body->choice.c1, c1);
  c1->present = type;
  return out;
}

void free_lpp_header(lpp_header_t *header)
{
  DevAssert(header != NULL);
  free(header->sequence_number);
  free(header->ack_indicator);
}

#ifdef ENABLE_TESTS
bool eq_lpp_header(const lpp_header_t *a, const lpp_header_t *b)
{
  _EQ_CHECK_INT(a->initiator, b->initiator);
  _EQ_CHECK_INT(a->transaction_number, b->transaction_number);
  _EQ_CHECK_INT(a->end_transaction, b->end_transaction);
  _EQ_CHECK_OPTIONAL_IE(a, b, sequence_number, _EQ_CHECK_INT);
  _EQ_CHECK_INT(a->ack_requested, b->ack_requested);
  _EQ_CHECK_OPTIONAL_IE(a, b, ack_indicator, _EQ_CHECK_INT);
  return true;
}
#endif

LPP_LPP_MessageBody__c1_PR get_lpp_message_type(const LPP_LPP_Message_t *pdu)
{
  const LPP_LPP_MessageBody_t *body = pdu->lpp_MessageBody;
  if (!body || body->present != LPP_LPP_MessageBody_PR_c1 || !body->choice.c1)
    return LPP_LPP_MessageBody__c1_PR_NOTHING;
  return body->choice.c1->present;
}
