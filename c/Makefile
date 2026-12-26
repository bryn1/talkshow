# c/Makefile — DEV-HOST build of the blcc C engine (M8 T1, MC 13792).
# SEEDING-HOST ACT, stated: this Makefile is built on VM350 with gcc
# 11.4.0 (PLAN-v2 §SEEDING row S1) and nothing else. The FINAL self-host
# path (T12, noa) never invokes gcc, make, or this file — "No external
# tools at all" (owner ruling 2026-12-25) binds that path, not this one.
CC ?= gcc
CFLAGS := -std=gnu11 -O2 -Wall -Wextra
BUILD := build

all: $(BUILD)/blcc $(BUILD)/test_main

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: src/main.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/blcc: $(BUILD)/main.o
	$(CC) $(CFLAGS) $^ -o $@

# The test binary relinks main.c with its main renamed, so test_main.c
# can check the version/usage entry IN-PROCESS (the link seam is this
# -D, not a copy of the logic).
$(BUILD)/main_test.o: src/main.c | $(BUILD)
	$(CC) $(CFLAGS) -Dmain=blcc_skel_main -c $< -o $@

$(BUILD)/test_main.o: src/test_main.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/test_main: $(BUILD)/main_test.o $(BUILD)/test_main.o
	$(CC) $(CFLAGS) $^ -o $@

test: all
	./$(BUILD)/test_main

clean:
	rm -rf $(BUILD)

.PHONY: all test clean
