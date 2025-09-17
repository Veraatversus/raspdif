TARGET_NAME ?= raspdif
PREFIX ?= /usr/local

BUILD_DIR ?= build
SRC_BASE ?= source
INC_BASE ?= include

MKDIR_P ?= mkdir -p

# Exclude the ALSA plugin source from the generic library sources
LIB_SRCS := $(shell find $(SRC_BASE) -path $(SRC_BASE)/alsa -prune -o -path $(SRC_BASE)/main.c -prune -o -name "*.c" -print)
SRCS := $(SRC_BASE)/main.c
INCS := $(shell find $(INC_BASE) -name "*.h")
ALSA_PLUGIN_SRCS := source/alsa/pcm_raspdif.c
OBJS := $(SRCS:%=$(BUILD_DIR)/%.o)
TARGET = $(BUILD_DIR)/$(TARGET_NAME)

INC_DIRS := include include/bcm283x /opt/vc/include
INC_FLAGS := $(addprefix -I ,$(INC_DIRS))

ALSA_LDFLAGS := $(shell pkg-config --libs alsa) -ldl -lasound -Wl,--export-dynamic

LDFLAGS := -L /opt/vc/lib -lm -lpthread
CPPFLAGS ?= $(INC_FLAGS) -MMD -I/usr/include/alsa 
CFLAGS ?= -Wall -Wno-missing-braces -fPIC
CC ?= clang
LIB_OBJS := $(LIB_SRCS:%=$(BUILD_DIR)/%.o)

ALSA_PLUGIN_DIR ?= /usr/lib/$(shell dpkg-architecture -q DEB_HOST_MULTIARCH)/alsa-lib
ALSA_PLUGIN_NAME = libasound_module_pcm_raspdif.so
ALSA_PLUGIN_OBJS := $(ALSA_PLUGIN_SRCS:%=$(BUILD_DIR)/%.o)
ALSA_PLUGIN_TARGET = $(BUILD_DIR)/$(ALSA_PLUGIN_NAME)

ALL_OBJS := $(OBJS) $(LIB_OBJS) $(ALSA_PLUGIN_OBJS)
DEPS := $(ALL_OBJS:.o=.d)

all: $(TARGET) $(ALSA_PLUGIN_TARGET)

$(TARGET): $(OBJS) $(LIB_OBJS)
	@echo "Linking command: $(CC) $(BUILD_DIR)/source/main.c.o $(filter-out $(BUILD_DIR)/source/main.c.o, $^) $(LDFLAGS) -o $@"
	$(CC) $(BUILD_DIR)/source/main.c.o $(filter-out $(BUILD_DIR)/source/main.c.o, $^) $(LDFLAGS) -o $@

# Explicit rule for the ALSA plugin object file to ensure correct flags are used.
$(ALSA_PLUGIN_OBJS): $(ALSA_PLUGIN_SRCS) $(INC_BASE)/git_version.h
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(shell pkg-config --cflags alsa) -c $< -o $@

# Generic rule for all other object files.
$(BUILD_DIR)/%.c.o: %.c $(INC_BASE)/git_version.h
	@$(MKDIR_P) $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@	

$(ALSA_PLUGIN_TARGET): $(ALSA_PLUGIN_OBJS) $(LIB_OBJS)
	$(CC) -shared $^ $(LDFLAGS) $(ALSA_LDFLAGS) -o $@

$(INC_BASE)/git_version.h: .FORCE
	echo "#define GIT_VERSION \"Commit: $(shell git describe --dirty --always --tags)\"" > $@-new; \
	cmp -s $@ $@-new || cp $@-new $@; \
	rm $@-new

.FORCE:

.PHONY: clean install uninstall
clean:
	$(RM) -r $(BUILD_DIR)

install: $(TARGET) $(ALSA_PLUGIN_TARGET)
	@$(MKDIR_P) $(DESTDIR)$(PREFIX)/bin
	cp $< $(DESTDIR)$(PREFIX)/bin/${TARGET_NAME}
	@$(MKDIR_P) $(DESTDIR)$(ALSA_PLUGIN_DIR)
	cp $(ALSA_PLUGIN_TARGET) $(DESTDIR)$(ALSA_PLUGIN_DIR)/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/${TARGET_NAME}
	rm -f $(DESTDIR)$(ALSA_PLUGIN_DIR)/$(ALSA_PLUGIN_NAME)

check-format:
	clang-format --Werror -n $(SRCS) $(INCS)

format:
	clang-format -i $(SRCS) $(INCS)

-include $(DEPS)
