.PHONY: build-test run tidy tidy-fix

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

# Build cbounded and run it on a project, e.g. make run test_targets/minitmpl
# The project needs a compile_commands.json, in <dir> or <dir>/build.
# The words after `run` are taken as the directory, not as more targets.
ifeq (run,$(firstword $(MAKECMDGOALS)))
DIR := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))
ifneq (,$(DIR))
.PHONY: $(DIR)
$(DIR): ; @:
endif
endif

# --fresh forces a full rebuild, so only use it if the normal configure fails.
# Only stdout is hidden: warnings and errors go to stderr and still show.
run:
	@test -n "$(DIR)" || { echo "Usage: make run <dir>"; exit 1; }
	@test -d "$(DIR)" || { echo "No such directory: $(DIR)"; exit 1; }
	@cmake -B build > /dev/null || cmake --fresh -B build > /dev/null
	@cmake --build build > /dev/null
	@./build/cbounded "$(DIR)"
