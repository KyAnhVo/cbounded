.PHONY: build-test

# Build a project in test_targets/, e.g. make build-test TEST=cyclic_test
# Available tests are:
# - acyclic_test
# - cyclic_test
# - minitmpl
build-test:
	@test -n "$(TEST)" || { echo "Usage: make build-test TEST=<dir>"; exit 1; }
	@test -f "test_targets/$(TEST)/CMakeLists.txt" || { echo "No such test: test_targets/$(TEST)"; exit 1; }
	cd "test_targets/$(TEST)" && cmake --fresh -B build && cmake --build build
