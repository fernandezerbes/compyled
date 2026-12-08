find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(
  LIT_EXECUTABLE
  NAMES llvm-lit lit
  HINTS ${LLVM_TOOLS_BINARY_DIR} REQUIRED)

# configure_file expands the @VARIABLES@, then file(GENERATE) expands the generator expressions,
# which are the only way of getting the path of a target's binary.
configure_file(lit.site.cfg.py.in lit.site.cfg.py.configured @ONLY)
file(
  GENERATE
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/lit.site.cfg.py
  INPUT ${CMAKE_CURRENT_BINARY_DIR}/lit.site.cfg.py.configured)

add_custom_target(
  check-cpy
  COMMAND ${LIT_EXECUTABLE} -sv ${CMAKE_CURRENT_BINARY_DIR}
  DEPENDS cpy
  USES_TERMINAL
  COMMENT "Running the lit tests")

add_test(NAME lit COMMAND ${LIT_EXECUTABLE} -sv ${CMAKE_CURRENT_BINARY_DIR})
