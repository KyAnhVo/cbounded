cmake_minimum_required(VERSION 3.20)
project(cbounded VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ====================== Boilerplate ===========================
add_executable(cbounded
  src/main.cpp
  src/load_file.cpp
  src/program.cpp
  src/model.cpp
)
target_include_directories(cbounded PRIVATE 
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(print_ir
  src/print_ir.cpp
  src/load_file.cpp
  src/program.cpp
  src/model.cpp
)
target_include_directories(print_ir PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ====================== LLVM stuffs ==========================

find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

target_include_directories(cbounded SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS})
target_include_directories(print_ir SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS})
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(cbounded PRIVATE ${LLVM_DEFINITIONS_LIST})
target_compile_definitions(print_ir PRIVATE ${LLVM_DEFINITIONS_LIST})

# Match LLVM's RTTI setting to avoid "undefined reference to typeinfo" errors
if(NOT LLVM_ENABLE_RTTI)
  target_compile_options(cbounded PRIVATE -fno-rtti)
  target_compile_options(print_ir PRIVATE -fno-rtti)
endif()

if(LLVM_LINK_LLVM_DYLIB)
  target_link_libraries(cbounded PRIVATE LLVM)      # single shared libLLVM.so
  target_link_libraries(print_ir PRIVATE LLVM)      # single shared libLLVM.so
else()
  llvm_map_components_to_libnames(LLVM_LIBS
    core irreader support passes transformutils analysis linker)
  target_link_libraries(cbounded PRIVATE ${LLVM_LIBS})
  target_link_libraries(print_ir PRIVATE ${LLVM_LIBS})
endif()

# ====================== Clang stuffs ==========================

find_package(Clang REQUIRED CONFIG)
message(STATUS "Using ClangConfig.cmake in: ${Clang_DIR}")

target_include_directories(cbounded SYSTEM PRIVATE ${CLANG_INCLUDE_DIRS})
target_include_directories(print_ir SYSTEM PRIVATE ${CLANG_INCLUDE_DIRS})

if(CLANG_LINK_CLANG_DYLIB)
  target_link_libraries(cbounded PRIVATE clang-cpp)     # single shared libclang-cpp.so
  target_link_libraries(print_ir PRIVATE clang-cpp)     # single shared libclang-cpp.so
else()
  target_link_libraries(cbounded PRIVATE clangTooling)
  target_link_libraries(print_ir PRIVATE clangTooling)
endif()

# ================= CXX standards and stuffs ===================
target_compile_features(cbounded PRIVATE cxx_std_23)
target_compile_features(print_ir PRIVATE cxx_std_23)

# ==================== Exceptions & warnings ====================
target_compile_options(cbounded PRIVATE
  -fno-exceptions         # any try/catch/throw is a compile error (LLVM does the same)

  -Wall -Wextra -Wpedantic
  -Werror=return-type     # non-void function that can end without returning
  -Wshadow                # inner variable hides an outer one
  -Wconversion            # implicit lossy conversions
  -Wsign-conversion       # implicit signed <-> unsigned
  -Wold-style-cast        # C-style casts
  -Wcast-qual             # casting away const
  -Wcast-align            # casts that increase required alignment
  -Wnon-virtual-dtor      # polymorphic class without a virtual destructor
  -Woverloaded-virtual    # hiding a virtual instead of overriding it
  -Wimplicit-fallthrough  # unannotated switch fallthrough
  -Wformat=2              # unsafe printf-style formats
  -Wnull-dereference
  -Wconditional-uninitialized
)
target_compile_options(print_ir PRIVATE
  -fno-exceptions         # any try/catch/throw is a compile error (LLVM does the same)

  -Wall -Wextra -Wpedantic
  -Werror=return-type     # non-void function that can end without returning
  -Wshadow                # inner variable hides an outer one
  -Wconversion            # implicit lossy conversions
  -Wsign-conversion       # implicit signed <-> unsigned
  -Wold-style-cast        # C-style casts
  -Wcast-qual             # casting away const
  -Wcast-align            # casts that increase required alignment
  -Wnon-virtual-dtor      # polymorphic class without a virtual destructor
  -Woverloaded-virtual    # hiding a virtual instead of overriding it
  -Wimplicit-fallthrough  # unannotated switch fallthrough
  -Wformat=2              # unsafe printf-style formats
  -Wnull-dereference
  -Wconditional-uninitialized
)
