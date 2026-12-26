CC := gcc
CFLAGS := -std=c17 -Wall -Wextra -Wpedantic -g
CPPFLAGS := -Ibackend/include $(shell pkg-config --cflags json-c)
LDLIBS := -lm -pthread $(shell pkg-config --libs json-c)

BUILD := build/engine
SRC := backend/src
TEST_DIR := tests

.RECIPEPREFIX := >

MODULES := process scheduler queue fcfs sjf srtn priority rr mlfq simulation request response

OBJECTS := $(addprefix $(BUILD)/,$(addsuffix .o,$(MODULES)))

TEST_NAMES := process fcfs sjf srtn priority rr mlfq simulation request response

TESTS := $(addprefix $(BUILD)/,$(addsuffix _test,$(TEST_NAMES)))

TEST_OBJECTS := $(addsuffix .o,$(TESTS))

.PHONY: all test clean rebuild

all: $(TESTS)
>@echo "Backend compilation completed."

$(BUILD):
>mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRC)/%.c | $(BUILD)
>$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -MMD -MP -c $< -o $@

$(BUILD)/%_test.o: $(TEST_DIR)/%_test.c | $(BUILD)
>$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -MMD -MP -c $< -o $@

$(BUILD)/%_test: $(BUILD)/%_test.o $(OBJECTS)
>$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

test: all
>@set -e; \
for test in $(TESTS); do \
    echo ""; \
    echo "Running $$test"; \
    echo "----------------------------------------"; \
    "$$test"; \
done; \
echo ""; \
echo "========================================"; \
echo "All backend test suites passed."; \
echo "========================================"

clean:
>rm -rf $(BUILD)
>@echo "Backend build files removed."

rebuild:
>$(MAKE) clean
>$(MAKE) all

.SECONDARY: $(OBJECTS) $(TEST_OBJECTS)

-include $(OBJECTS:.o=.d)
-include $(TEST_OBJECTS:.o=.d)
