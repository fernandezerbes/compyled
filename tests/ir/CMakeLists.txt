add_executable(ir_test IRGeneratorTest.cpp)
target_link_libraries(ir_test GTest::gtest_main cpy_frontend cpy_ir)

gtest_discover_tests(ir_test)
