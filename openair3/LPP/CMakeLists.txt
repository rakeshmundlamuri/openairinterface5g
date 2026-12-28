# SPDX-License-Identifier: LicenseRef-CSSL-1.0

add_subdirectory(MESSAGES)

add_library(lpp_ue STATIC
            lpp_common.c
            lpp_ue_decoder.c
            lpp_ue_encoder.c
            lpp_ue_handlers.c
            lpp_ue_capability_transfer.c
            lpp_ue_capabilities.c
            lpp_ue_location_information_transfer.c
)
target_link_libraries(lpp_ue PUBLIC asn1_lpp UTIL)
target_include_directories(lpp_ue PUBLIC ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

if(ENABLE_TESTS)
  target_compile_definitions(lpp_ue PRIVATE ENABLE_TESTS)
  add_subdirectory(tests)
endif()
