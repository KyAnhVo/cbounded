.PHONY: help build-test run print print-libc tidy tidy-fix

# First target, so a bare `make` prints this too. Update it when adding targets.
help:
	@echo "Usage: make <target> [<dir>] [TEST=<name>]"
	@echo
	@echo "Targets:"
	@echo "  help                    Show this message"
	@echo "  run <dir>               Build cbounded and run it on the project in <dir>"
	@echo "  print <dir>             Build print_ir and run it on the project in <dir>"
	@echo "  print-libc              Build libc-stuffs if needed, then print it"
	@echo "  build-test TEST=<name>  Build the test project test_targets/<name>"
	@echo "  tidy                    Run clang-tidy on src/"
	@echo "  tidy-fix                Apply clang-tidy fixes, then format src/ and include/"
	@echo
	@echo "<dir> needs a compile_commands.json, in <dir> or <dir>/build."
	@echo
	@echo "Examples:"
	@echo "  make build-test TEST=minitmpl"
	@echo "  make run test_targets/minitmpl"
	@echo "  make print libc-stuffs"

# Build a project in test_targets/, e.g. make build-test TEST=cyclic_test
# Available tests are:
# - acyclic_test
# - cyclic_test
# - minitmpl
build-test:
	@test -n "$(TEST)" || { echo "Usage: make build-test TEST=<dir>"; exit 1; }
	@test -f "test_targets/$(TEST)/CMakeLists.txt" || { echo "No such test: test_targets/$(TEST)"; exit 1; }
	cd "test_targets/$(TEST)" && cmake --fresh -B build && cmake --build build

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

# Both take a project directory, which needs a compile_commands.json in <dir> or
# <dir>/build:
# - make run <dir>: build cbounded and run it, e.g. make run test_targets/minitmpl
# - make print <dir>: build print_ir and run it, e.g. make print libc-stuffs
# The words after `run`/`print` are taken as the directory, not as more targets.
ifneq (,$(filter run print,$(firstword $(MAKECMDGOALS))))
DIR := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))
ifneq (,$(DIR))
.PHONY: $(DIR)
$(DIR): ; @:
endif
endif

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
