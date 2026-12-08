add_library(cpy_codegen STATIC CodeGenerator.cpp)

# Find the libraries that correspond to the LLVM components that we wish to use
llvm_map_components_to_libnames(
  llvm_libs
  support
  core
  irreader
  passes
  support
  native)

# Link against LLVM libraries
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
target_link_libraries(cpy_codegen PRIVATE ${llvm_libs} cpy_ir)
target_compile_definitions(cpy_codegen PRIVATE ${LLVM_DEFINITIONS_LIST})

target_include_directories(cpy_codegen PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_include_directories(cpy_codegen SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS})
