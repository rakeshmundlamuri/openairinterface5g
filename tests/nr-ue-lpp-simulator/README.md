<!-- SPDX-License-Identifier: CC-BY-4.0 -->

This is a simple standalone tester for the LPP messages of the nrUE (TS 37.355, carried in 5G NAS Transport, TS 24.501). It connects to the AMF, registers a simulated UE and answers the LMF with the real UE LPP and NAS code, without the overhead of a full Radio Access Network (PHY/MAC/RLC/RRC).

[[_TOC_]]

# Overview
The tester is based on `nr-ue-nas-simulator`: it acts as a simulated gNB and UE, and bridges the NAS messages of the UE NAS layer directly to NGAP. After the registration and the PDU session establishment it stays registered and waits for the LMF:
```
        +-------+                 +-------+
        |  LMF  |<--- HTTP POST---| User  |
        +-------+                 +-------+
            |
            | Nlmf
            |
        +-------+
        |  AMF  |
        +-------+
            |
 NGAP / NAS |  (DL NAS Transport / UL NAS Transport carrying LPP)
            |
        +-------+
        |tester | (nr-ue-lpp-simulator-test)
        +-------+
```
A test scenario is fixed to these steps:
1. The 5G Core Network and the LMF are deployed.
2. The tester connects to the AMF (NG Setup), registers the UE and establishes a PDU session.
3. The user initiates a positioning procedure with an HTTP POST to the LMF.
4. The LMF sends an LPP Request Capabilities to the UE through the AMF (DL NAS Transport). The UE answers with an LPP Provide Capabilities (UL NAS Transport), which the AMF forwards to the LMF.
5. The LMF selects a positioning method and sends an LPP Request Location Information. The UE answers with an LPP Provide Location Information with synthetic measurements of two TRPs, for the method requested: DL-TDOA (RSTD) or Multi-RTT (UE Rx-Tx time difference).

The tester deregisters the UE and exits successfully once it has seen all the expected UL LPP messages of the exchange. If the exchange is not complete within `--lpp-timeout-s` seconds, it fails.

By default, the capabilities reported are the NR DL-TDOA capabilities of the nrUE in the band given by `--nr-band` (78 by default).

# Usage
**1. Core Network and LMF**

Deploy the OAI 5G Core with an AMF that forwards LPP to the LMF (`enable_lmf: yes` and the `lmf` NF in the AMF configuration) and an LMF that supports LPP over N1. The UE of `test.conf` has the IMSI `001010000000001`, which has to be in the subscriber database. The gNB ID and the UE are the ones of the other gNB and UE: stop them when they are deployed.

**2. Building the Tester**

    cd ~/openairinterface5g
    mkdir build && cd build && cmake .. -GNinja && ninja nr-ue-lpp-simulator-test

**3. Running the Tester**

    LD_LIBRARY_PATH=. ./tests/nr-ue-lpp-simulator/nr-ue-lpp-simulator-test \
      -O ../tests/nr-ue-lpp-simulator/test.conf --lpp-timeout-s 120

**4. Initiating the Procedure**

When the tester logs that the UE is registered with a PDU session, trigger the positioning procedure at the LMF (the request depends on the LMF, e.g.):

    curl -X POST -H "Content-Type: application/json" \
      -d '{"correlationID": "test-1", "supi": "001010000000001",
           "locationQoS": {"responseTime": "DELAY_TOLERANT", "lcsQosClass": "BEST_EFFORT", "hAccuracy": 10, "verticalRequested": false},
           "ncgi": {"plmnId": {"mcc": "001", "mnc": "01"}, "nrCellId": "0000E0001"}}' \
      http://<lmf>:4333/nlmf-loc/v1/determine-location

The tester logs `The UE sends an LPP Provide Capabilities in UL NAS Transport` and `Simulator flow finished successfully!`.

The tester also logs `The UE sends an LPP Provide Location Information in UL NAS Transport` and checks its content: it fails if the method answered has no measurements.

# Limitations
- The LMF continues the positioning procedure after the messages checked by the tester: its positioning request may end with an error, which does not matter for this tester.
- The reply is recognised by the container type of the UL NAS Transport, which is only readable with the null NAS ciphering algorithm (EA0).
- The method of the exchange is the one the UE offers and the LMF selects: the default capabilities of the UE are NR DL-TDOA, so the NR Multi-RTT measurements are only used when the UE offers NR Multi-RTT.
- The measurements are synthetic and do not come from PRS measurements.
- The tester is a standalone validation tool and does not represent an integrated end-to-end UE setup.
