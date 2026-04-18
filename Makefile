CC := gcc
AR := ar

CFLAGS := -Wall -Wextra -Wpedantic -std=c11 -Iinclude
LIB_CFLAGS := $(CFLAGS) -fPIC

SRC_DIR := src
TEST_DIR := tests
BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj
BIN_DIR := $(BUILD_DIR)/bin
LIB_DIR := $(BUILD_DIR)/lib
TEST_BIN_DIR := $(BIN_DIR)/tests

LIB_NAME := cspc
STATIC_LIB := $(LIB_DIR)/lib$(LIB_NAME).a
SHARED_LIB := $(LIB_DIR)/lib$(LIB_NAME).so

LIB_SRCS := $(wildcard $(SRC_DIR)/*.c)
TEST_SRCS := $(wildcard $(TEST_DIR)/*.c)

LIB_OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/$(SRC_DIR)/%.o,$(LIB_SRCS))
TEST_OBJS := $(patsubst $(TEST_DIR)/%.c,$(OBJ_DIR)/$(TEST_DIR)/%.o,$(TEST_SRCS))
TEST_BINS := $(patsubst $(TEST_DIR)/%.c,$(TEST_BIN_DIR)/%,$(TEST_SRCS))

.PHONY: all lib static shared test clean

all: lib $(TEST_BINS)

lib: static shared

static: $(STATIC_LIB)

shared: $(SHARED_LIB)

test: $(TEST_BINS)
	@for test_bin in $(TEST_BINS); do \
		"./$$test_bin"; \
	done

$(STATIC_LIB): $(LIB_OBJS) | $(LIB_DIR)
	$(AR) rcs $@ $(LIB_OBJS)

$(SHARED_LIB): $(LIB_OBJS) | $(LIB_DIR)
	$(CC) -shared $(LIB_OBJS) -o $@

$(TEST_BIN_DIR)/%: $(OBJ_DIR)/$(TEST_DIR)/%.o $(STATIC_LIB) | $(TEST_BIN_DIR)
	$(CC) $< $(STATIC_LIB) -o $@

$(OBJ_DIR)/$(SRC_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)/$(SRC_DIR)
	$(CC) $(LIB_CFLAGS) -c $< -o $@

$(OBJ_DIR)/$(TEST_DIR)/%.o: $(TEST_DIR)/%.c | $(OBJ_DIR)/$(TEST_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/$(SRC_DIR) $(OBJ_DIR)/$(TEST_DIR) $(BIN_DIR) $(TEST_BIN_DIR) $(LIB_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
