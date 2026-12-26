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
)
target_include_directories(cbounded PRIVATE 
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ====================== LLVM stuffs ==========================

find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

target_include_directories(cbounded SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS})
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(cbounded PRIVATE ${LLVM_DEFINITIONS_LIST})

# Match LLVM's RTTI setting to avoid "undefined reference to typeinfo" errors
if(NOT LLVM_ENABLE_RTTI)
  target_compile_options(cbounded PRIVATE -fno-rtti)
endif()

if(LLVM_LINK_LLVM_DYLIB)
  target_link_libraries(cbounded PRIVATE LLVM)      # single shared libLLVM.so
else()
  llvm_map_components_to_libnames(LLVM_LIBS
    core irreader support passes transformutils analysis linker)
  target_link_libraries(cbounded PRIVATE ${LLVM_LIBS})
endif()

# ====================== Clang stuffs ==========================

find_package(Clang REQUIRED CONFIG)
message(STATUS "Using ClangConfig.cmake in: ${Clang_DIR}")

target_include_directories(cbounded SYSTEM PRIVATE ${CLANG_INCLUDE_DIRS})

if(CLANG_LINK_CLANG_DYLIB)
  target_link_libraries(cbounded PRIVATE clang-cpp)     # single shared libclang-cpp.so
else()
  target_link_libraries(cbounded PRIVATE clangTooling)
endif()

# ================= CXX standards and stuffs ===================
target_compile_features(cbounded PRIVATE cxx_std_23)
