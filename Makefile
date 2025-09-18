TARGET_NAME ?= raspdif
PREFIX ?= /usr/local

BUILD_DIR ?= build
SRC_BASE ?= source
INC_BASE ?= include

MKDIR_P ?= mkdir -p

SRCS := $(shell find $(SRC_BASE) -name "*.cpp" -or -name "*.c" -not -path "*/tests/*")
INCS := $(shell find $(INC_BASE) -name "*.h")
OBJS := $(SRCS:%=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)
TARGET = $(BUILD_DIR)/$(TARGET_NAME)

# Unity Test Framework
UNITY_DIR = vendor/unity
UNITY_SRC = $(UNITY_DIR)/src/unity.c
UNITY_INC = -I$(UNITY_DIR)/src

INC_DIRS := $(shell find $(INC_BASE) -type d)
INC_FLAGS := $(addprefix -I ,$(INC_DIRS))

# Use system libraspberrypi? Default 0 (use local shim)
USE_SYSTEM_BCM ?= 0

ifeq ($(USE_SYSTEM_BCM),1)
	# If using system bcm, add standard VC include and link libraries
	INC_DIRS := $(INC_DIRS) /opt/vc/include
	INC_FLAGS := $(addprefix -I ,$(INC_DIRS))
	LDFLAGS := -L /opt/vc/lib -lbcm_host -lm -lvcos -lpthread -lstdc++
	# Exclude local shim from sources
	SRCS := $(filter-out source/bcm_host.c,$(SRCS))
else
	LDFLAGS := -lm -lpthread -lstdc++
endif
CPPFLAGS ?= $(INC_FLAGS) -MMD 
# Performance-oriented compiler flags for Raspberry Pi 4
CFLAGS ?= -Wall -Wno-missing-braces -O3 -march=armv8-a -mtune=cortex-a72 -fdata-sections -ffunction-sections -flto
LDFLAGS += -Wl,--gc-sections -flto
CC = clang

all: $(TARGET)

# Test targets
TEST_SRCS := $(wildcard source/tests/*.c)
TEST_TARGETS := $(TEST_SRCS:source/tests/%.c=$(BUILD_DIR)/tests/%)
TEST_OBJS := $(TEST_SRCS:%.c=$(BUILD_DIR)/%.o)

.PHONY: test
test: download-unity $(TEST_TARGETS)
	@echo "Running tests..."
	@for test in $(TEST_TARGETS); do \
		if [ -x $$test ]; then \
			echo "Running $$test..."; \
			sudo $$test || exit 1; \
		fi \
	done

TEST_COMMON_SRCS := source/bcm283x/bcm283x_dma.c \
                  source/bcm283x/bcm283x.c \
                  source/bcm_host.c \
                  source/memory.c \
                  source/log.c

$(BUILD_DIR)/tests/%: $(BUILD_DIR)/tests/%.o $(BUILD_DIR)/tests/dma_test_common.o $(UNITY_SRC) $(TEST_COMMON_SRCS:%.c=$(BUILD_DIR)/%.o)
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/tests/%.o: source/tests/%.c
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(UNITY_INC) -c $< -o $@

# For DMA cache test we need all the low-level stuff
$(BUILD_DIR)/tests/dma_cache_test: source/tests/dma_cache_test.c source/bcm283x/bcm283x_dma.c source/bcm283x/bcm283x.c source/mailbox.c source/bcm_host.c source/log.c source/memory.c
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ $(LDFLAGS) -o $@

# For SPDIF test we just need spdif.c
$(BUILD_DIR)/tests/spdif_test: source/tests/spdif_test.c source/spdif.c
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ $(LDFLAGS) -o $@

# Simple tone generator test
$(BUILD_DIR)/tests/tone_test: source/tests/tone_test.c
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ $(LDFLAGS) -o $@

# Small mmap repro utility
$(BUILD_DIR)/tests/map_test: source/tests/map_test.c
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@

# For PCM test we need bcm283x_pcm.c and related files
$(BUILD_DIR)/tests/pcm_test: source/tests/pcm_test.c source/tests/bcm283x_pcm_test.c source/bcm283x/bcm283x_pcm.c source/bcm283x/bcm283x.c source/bcm_host.c source/memory.c source/log.c $(UNITY_SRC)
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(UNITY_INC) $^ $(LDFLAGS) -o $@

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@ 

$(BUILD_DIR)/%.c.o: %.c $(INC_BASE)/git_version.h
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@	

$(INC_BASE)/git_version.h: .FORCE
	echo "#define GIT_VERSION \"Commit: $(shell git describe --dirty --always --tags)\"" > $@-new; \
	cmp -s $@ $@-new || cp $@-new $@; \
	rm $@-new

.FORCE:

.PHONY: clean install uninstall download-unity
clean:
	$(RM) -r $(BUILD_DIR)

# Download and extract Unity Test Framework
download-unity:
	@if [ ! -d $(UNITY_DIR) ]; then \
		echo "Downloading Unity Test Framework..."; \
		mkdir -p vendor; \
		curl -L https://github.com/ThrowTheSwitch/Unity/archive/master.tar.gz | tar xz -C vendor; \
		mv vendor/Unity-master $(UNITY_DIR); \
	fi

install: $(TARGET)
	@$(MKDIR_P) $(DESTDIR)$(PREFIX)/bin
	cp $< $(DESTDIR)$(PREFIX)/bin/${TARGET_NAME}

	# Install helper scripts from tools/ to $(PREFIX)/bin
	@if [ -d tools ]; then \
		for s in tools/*; do \
			if [ -f "$$s" ] && [ -x "$$s" ]; then \
				cp "$$s" $(DESTDIR)$(PREFIX)/bin/; \
			fi; \
		done; \
	fi

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/${TARGET_NAME}

	# Remove installed helper scripts
	@if [ -d tools ]; then \
		for s in tools/*; do \
			if [ -f "$$s" ] && [ -x "$$s" ]; then \
				rm -f $(DESTDIR)$(PREFIX)/bin/$$(basename "$$s"); \
			fi; \
		done; \
	fi

check-format:
	clang-format-16 --Werror -n $(SRCS) $(INCS)

format:
	clang-format-16 -i $(SRCS) $(INCS)

-include $(DEPS)
