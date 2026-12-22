# SPDX-License-Identifier: LicenseRef-CSSL-1.0

add_executable(lpp_lib_test lpp_lib_test.c)
add_dependencies(tests lpp_lib_test)
add_test(NAME lpp_lib_test COMMAND lpp_lib_test)
target_link_libraries(lpp_lib_test PRIVATE lpp_ue minimal_lib)
target_compile_definitions(lpp_lib_test PRIVATE ENABLE_TESTS)
