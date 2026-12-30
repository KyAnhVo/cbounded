.PHONY: help build-test run print print-libc tidy tidy-fix

# First target, so a bare `make` prints this too. Update it when adding targets.
help:
	@echo "Usage: make <target> [<dir>]"
	@echo
	@echo "Targets:"
	@echo "  help                    Show this message"
	@echo "  run <dir>               Build cbounded and run it on the project in <dir>"
	@echo "  print <dir>             Build print_ir and run it on the project in <dir>"
	@echo "  print-libc              Build libc-stuffs if needed, then print it"
	@echo "  build-test <dir>        Build the CMake project in <dir>"
	@echo "  tidy                    Run clang-tidy on src/"
	@echo "  tidy-fix                Apply clang-tidy fixes, then format src/ and include/"
	@echo
	@echo "For run and print, <dir> needs a compile_commands.json, in <dir> or <dir>/build."
	@echo
	@echo "Examples:"
	@echo "  make build-test test_targets/minitmpl"
	@echo "  make run test_targets/minitmpl"
	@echo "  make print libc-stuffs"

# Run clang-tidy on src/ in parallel. Headers in include/ are checked through
# the sources that include them (see HeaderFilterRegex in .clang-tidy).
tidy:
	@test -f build/compile_commands.json || { echo "No compilation database, run: cmake -B build"; exit 1; }
	@printf '%s\n' src/*.cpp | xargs -P "$$(nproc)" -I{} clang-tidy --quiet -p build {}

# Apply clang-tidy's automatic fixes, then format src/ and include/.
# One process on purpose: parallel fixes could edit the same header at once.
tidy-fix:
	@test -f build/compile_commands.json || { echo "No compilation database, run: cmake -B build"; exit 1; }
	clang-tidy --quiet --fix --format-style=file -p build src/*.cpp
	clang-format -i src/*.cpp include/*.hpp

# These take a project directory:
# - make build-test <dir>: build the project itself, e.g. one in test_targets/
# - make run <dir>: build cbounded and run it on the project
# - make print <dir>: build print_ir and run it on the project
# run and print need a compile_commands.json, in <dir> or <dir>/build.
# The words after the target are taken as the directory, not as more targets.
ifneq (,$(filter build-test run print,$(firstword $(MAKECMDGOALS))))
DIR := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))
ifneq (,$(DIR))
.PHONY: $(DIR)
$(DIR): ; @:
endif
endif

build-test:
	@test -n "$(DIR)" || { echo "Usage: make $@ <dir>"; exit 1; }
	@test -f "$(DIR)/CMakeLists.txt" || { echo "No CMakeLists.txt in: $(DIR)"; exit 1; }
	cmake --fresh -S "$(DIR)" -B "$(DIR)/build" && cmake --build "$(DIR)/build"

# The executable to build and run
run: BIN := cbounded
print: BIN := print_ir

# --fresh forces a full rebuild, so only use it if the normal configure fails.
# Only stdout is hidden: warnings and errors go to stderr and still show.
run print:
	@test -n "$(DIR)" || { echo "Usage: make $@ <dir>"; exit 1; }
	@test -d "$(DIR)" || { echo "No such directory: $(DIR)"; exit 1; }
	@cmake -B build > /dev/null || cmake --fresh -B build > /dev/null
	@cmake --build build --target $(BIN) > /dev/null
	@./build/$(BIN) "$(DIR)"

# Build libc-stuffs (only what changed), then run print_ir on it
print-libc:
	@cmake -S libc-stuffs -B libc-stuffs/build > /dev/null
	@cmake --build libc-stuffs/build > /dev/null
	@$(MAKE) --no-print-directory print libc-stuffs
