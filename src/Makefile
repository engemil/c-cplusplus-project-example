.DEFAULT_GOAL := release

CC := gcc
CXX := g++
WARNINGS := -Wall -Wextra -Wpedantic
SANITIZERS := -fsanitize=address,undefined
GTEST_LIBS := -lgtest_main -lgtest -pthread
MEMCHECK := valgrind --quiet --leak-check=full --show-leak-kinds=definite,possible \
            --errors-for-leak-kinds=definite,possible --error-exitcode=99
VERSION_FILE := ../VERSION
APP_VERSION := $(file <$(VERSION_FILE))
VERSION_CPPFLAGS := -DWORD_COUNT_VERSION='"$(APP_VERSION)"'

BUILD := build
TOOLCHAIN := $(BUILD)/.toolchain
RELEASE := $(BUILD)/release
DEBUG := $(BUILD)/debug
SANITIZED := $(BUILD)/sanitize
COVERED := $(BUILD)/coverage
FUZZ := $(BUILD)/fuzz
APP_NAME := word-count-$(APP_VERSION)
RELEASE_APP := $(RELEASE)/$(APP_NAME)
DEBUG_APP := $(DEBUG)/$(APP_NAME)-debug
SANITIZED_APP := $(SANITIZED)/$(APP_NAME)-sanitize
COVERED_APP := $(COVERED)/$(APP_NAME)-coverage
DEBUG_EDITOR_APP := $(DEBUG)/.word-count-debug
APPS := $(RELEASE_APP) $(DEBUG_APP) $(SANITIZED_APP) $(COVERED_APP)
PACKAGE_DIR := $(BUILD)/package
PACKAGE_ARCHIVE := $(APP_NAME)-linux-x86_64.tar.gz

DEBUG_UNIT_TEST := $(DEBUG)/word_count_test-debug
DEBUG_CLI_TEST := $(DEBUG)/word_count_cli_test-debug
UNIT_TESTS := $(addsuffix /word_count_test,$(SANITIZED) $(COVERED))
CLI_TESTS := $(addsuffix /word_count_cli_test,$(SANITIZED) $(COVERED))

.PHONY: release debug run-release run-debug rebuild rebuild-release rebuild-debug build-test test \
        analyze-sanitize analyze-valgrind analyze-static analyze-gcc analyze-cppcheck \
        analyze-clang-tidy coverage fuzz format format-check package clean check-toolchain

release: $(RELEASE_APP)

debug: $(DEBUG_EDITOR_APP)

package: $(RELEASE_APP) ../LICENSE
	@test "$$(uname -s):$$(uname -m)" = Linux:x86_64 || { \
	    printf '%s\n' 'Packaging requires Linux x86-64.' >&2; exit 1; \
	}
	mkdir -p "$(PACKAGE_DIR)"
	tar -czf "$(PACKAGE_DIR)/$(PACKAGE_ARCHIVE)" \
	    -C "$(RELEASE)" "$(notdir $<)" -C "$(abspath ..)" LICENSE
	cd "$(PACKAGE_DIR)" && sha256sum "$(PACKAGE_ARCHIVE)" > "$(PACKAGE_ARCHIVE).sha256"

# Export the literal value so Make and the shell don't interpret the input as code.
TEXT ?= one two
unexport TEXT
run-release run-debug: private export WORD_COUNT_TEXT := $(value TEXT)

run-release: $(RELEASE_APP)
	@./$< "$$WORD_COUNT_TEXT"

run-debug: $(DEBUG_APP)
	@./$< "$$WORD_COUNT_TEXT"

rebuild: rebuild-release

rebuild-release:
	$(MAKE) -B release

rebuild-debug:
	$(MAKE) -B debug

build-test: $(DEBUG_UNIT_TEST) $(DEBUG_CLI_TEST)

test: build-test
	$(DEBUG_UNIT_TEST)
	WORD_COUNT_BIN="$(DEBUG_APP)" $(DEBUG_CLI_TEST)

analyze-sanitize: $(SANITIZED)/word_count_test $(SANITIZED)/word_count_cli_test
	$(SANITIZED)/word_count_test
	WORD_COUNT_BIN="$(SANITIZED_APP)" $(SANITIZED)/word_count_cli_test

analyze-valgrind: build-test
	$(MEMCHECK) $(DEBUG_UNIT_TEST)
	WORD_COUNT_BIN="$(DEBUG_APP)" \
	    $(MEMCHECK) --trace-children=yes --log-fd=3 $(DEBUG_CLI_TEST) 3>&2

analyze-static: analyze-gcc analyze-cppcheck analyze-clang-tidy

analyze-gcc:
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) -Werror -fanalyzer -c word_count.c -o /dev/null

analyze-cppcheck:
	cppcheck --std=c17 --std=c++17 --enable=warning,performance,portability \
	    --error-exitcode=1 --template=gcc -I. word_count.c
	cppcheck --std=c++17 --enable=warning,performance,portability \
	    --error-exitcode=1 --template=gcc -I. $(VERSION_CPPFLAGS) main.cpp

analyze-clang-tidy:
	clang-tidy-19 --config-file=../.clang-tidy word_count.c -- -std=c17 $(CPPFLAGS)
	clang-tidy-19 --config-file=../.clang-tidy main.cpp -- -std=c++17 $(CPPFLAGS) $(VERSION_CPPFLAGS)

coverage: $(COVERED)/word_count_test $(COVERED)/word_count_cli_test
	rm -f $(COVERED)/*.gcda
	$(COVERED)/word_count_test
	WORD_COUNT_BIN="$(COVERED_APP)" $(COVERED)/word_count_cli_test
	lcov --capture --directory "$(COVERED)" --include "$(CURDIR)/*" \
	    --branch-coverage --output-file "$(COVERED)/lcov.info"
	genhtml --branch-coverage --output-directory "$(COVERED)/html" "$(COVERED)/lcov.info"

# Opt-in only: no default, test, or CI target depends on this build.
fuzz: $(FUZZ)/word_count_fuzz
	AFL_AUTORESUME=1 afl-fuzz -i ../tests/fuzz/corpus -o $(FUZZ)/findings -- $<

format format-check:
	sh ../scripts/format.sh $@

clean:
	rm -rf $(BUILD)

$(RELEASE)/%.o: MODE_FLAGS := -O2 -DNDEBUG
$(DEBUG)/%.o: MODE_FLAGS := -O0 -g -Werror
$(SANITIZED)/%.o: MODE_FLAGS := -O1 -g $(SANITIZERS) -fno-omit-frame-pointer -fno-sanitize-recover=all
$(SANITIZED_APP) $(SANITIZED)/word_count_test $(SANITIZED)/word_count_cli_test: MODE_LDFLAGS := $(SANITIZERS)
$(COVERED)/main.o $(COVERED)/word_count.o: MODE_FLAGS := -O0 -g --coverage -fprofile-abs-path
$(COVERED_APP) $(COVERED)/word_count_test: MODE_LDFLAGS := --coverage

$(RELEASE_APP): $(RELEASE)/main.o $(RELEASE)/word_count.o
$(DEBUG_APP): $(DEBUG)/main.o $(DEBUG)/word_count.o
$(SANITIZED_APP): $(SANITIZED)/main.o $(SANITIZED)/word_count.o
$(COVERED_APP): $(COVERED)/main.o $(COVERED)/word_count.o
$(APPS):
	$(CXX) $(LDFLAGS) $(MODE_LDFLAGS) $^ $(LDLIBS) -o $@

# VS Code launch and TestMate need a fixed path; the executable itself is versioned.
$(DEBUG_EDITOR_APP): $(DEBUG_APP)
	ln -sfn $(notdir $<) $@

$(DEBUG_UNIT_TEST): $(DEBUG)/word_count_test.o $(DEBUG)/word_count.o
$(DEBUG_CLI_TEST): $(DEBUG)/word_count_cli_test.o | $(DEBUG_EDITOR_APP)
$(UNIT_TESTS): $(BUILD)/%/word_count_test: $(BUILD)/%/word_count_test.o $(BUILD)/%/word_count.o
$(CLI_TESTS): $(BUILD)/%/word_count_cli_test: $(BUILD)/%/word_count_cli_test.o
$(SANITIZED)/word_count_cli_test: | $(SANITIZED_APP)
$(COVERED)/word_count_cli_test: | $(COVERED_APP)
$(DEBUG_UNIT_TEST) $(DEBUG_CLI_TEST) $(UNIT_TESTS) $(CLI_TESTS):
	$(CXX) $(LDFLAGS) $(MODE_LDFLAGS) $^ $(GTEST_LIBS) $(LDLIBS) -o $@

# The host and dev containers share build/, but their compilers and checkout paths can differ.
$(TOOLCHAIN): check-toolchain
	@mkdir -p $(@D)
	@set -e; stamp=$$(mktemp "$@.XXXXXX"); \
	    trap 'rm -f "$$stamp"' EXIT; \
	    { printf '%s\n' "$(CURDIR)" "$(CC)" "$(CXX)"; $(CC) --version; $(CXX) --version; } > "$$stamp"; \
	    if ! cmp -s "$$stamp" "$@"; then mv -f "$$stamp" "$@"; fi

$(BUILD)/%/main.o: main.cpp word_count.h Makefile $(VERSION_FILE) $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(VERSION_CPPFLAGS) $(CXXFLAGS) -std=c++17 $(WARNINGS) $(MODE_FLAGS) -c $< -o $@

$(BUILD)/%/word_count.o: word_count.c word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) $(MODE_FLAGS) -c $< -o $@

$(BUILD)/%/word_count_test.o: ../tests/unit/word_count_test.cpp word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -I. -std=c++17 $(WARNINGS) $(MODE_FLAGS) -pthread -c $< -o $@

$(BUILD)/%/word_count_cli_test.o: ../tests/integration/word_count_cli_test.cpp Makefile $(VERSION_FILE) $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(VERSION_CPPFLAGS) $(CXXFLAGS) -std=c++17 $(WARNINGS) $(MODE_FLAGS) -pthread -c $< -o $@

$(FUZZ)/word_count_fuzz: ../tests/fuzz/word_count_fuzz.c word_count.c word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	afl-clang-fast $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) -O2 -g -I. \
	    $(LDFLAGS) $(filter %.c,$^) $(LDLIBS) -o $@
