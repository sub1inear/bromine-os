################################################################################
######################### User configurable parameters #########################
# filename extensions
CEXTS:=c
ASMEXTS:=s S
CXXEXTS:=cpp c++ cc

# probably shouldn't modify these, but you may need them below
ROOT=.
FWDIR:=$(ROOT)/firmware
BINDIR=$(ROOT)/bin
SRCDIR=$(ROOT)/src
INCDIR=$(ROOT)/include
SDKDIR=$(ROOT)/sdk
RTOSDIR=$(ROOT)/freertos
PORTDIR=$(ROOT)/port/v5
EXTRA_INCDIR=$(SDKDIR)/include $(PORTDIR) $(RTOSDIR)/include $(RTOSDIR)/portable/GCC/ARM_CA9

# Directories to be excluded from all builds
EXCLUDE_SRCDIRS+=$(SRCDIR)/tests

C_STANDARD=gnu2x
CXX_STANDARD=gnu++23

WARNFLAGS+=-Wall -Wpedantic
EXTRA_CFLAGS+=
EXTRA_CXXFLAGS=-D_PROS_KERNEL_SUPPRESS_LLEMU_WARNING

.DEFAULT_GOAL=quick
USE_PACKAGE:=0

# Set this to 1 to add additional rules to compile your project as a PROS library template
IS_LIBRARY:=1
LIBNAME:=libpros
VERSION=$(shell cat $(ROOT)/version)
# EXCLUDE_SRC_FROM_LIB= $(SRCDIR)/unpublishedfile.c
EXCLUDE_SRC_FROM_LIB+=$(EXCLUDE_SRCDIRS)
# this line excludes opcontrol.c and similar files
EXCLUDE_SRC_FROM_LIB+=$(foreach file, $(SRCDIR)/main,$(foreach cext,$(CEXTS),$(file).$(cext)) $(foreach cxxext,$(CXXEXTS),$(file).$(cxxext)))

# files that get distributed to every user (beyond your source archive) - add
# whatever files you want here. This line is configured to add all header files
# that are in the the include directory get exported
TEMPLATE_FILES=$(ROOT)/common.mk $(FWDIR)/v5.ld $(FWDIR)/v5-common.ld $(FWDIR)/v5-hot.ld
TEMPLATE_FILES+=$(FWDIR)/libc.a $(FWDIR)/libm.a
TEMPLATE_FILES+= $(INCDIR)/api.h $(INCDIR)/main.h $(INCDIR)/pros/*.*
TEMPLATE_FILES+= $(SRCDIR)/main.cpp
TEMPLATE_FILES+= $(ROOT)/template-gitignore

SDK_OBJ=$(patsubst $(SDKDIR)/src/%,$(BINDIR)/sdk/%.o,$(wildcard $(SDKDIR)/src/*.c))

RTOS_SRC=$(addprefix $(RTOSDIR)/,tasks.c queue.c list.c timers.c stream_buffer.c portable/MemMang/heap_4.c)
RTOS_SRC+=$(addprefix $(RTOSDIR)/portable/GCC/ARM_CA9/,port.c portASM.S)
RTOS_OBJ=$(patsubst $(RTOSDIR)/%,$(BINDIR)/freertos/%.o,$(RTOS_SRC))

PORT_OBJ=$(patsubst $(PORTDIR)/%,$(BINDIR)/port/%.o,$(wildcard $(PORTDIR)/*.c $(PORTDIR)/*.S))

EXTRA_LIB_DEPS=$(SDK_OBJ) $(RTOS_OBJ) $(PORT_OBJ)

################################################################################
################################################################################
########## Nothing below this line should be edited by typical users ###########
ifneq ($(filter template,$(MAKECMDGOALS)),)
.PHONY: $(MAKECMDGOALS)
$(firstword $(MAKECMDGOALS)):
	@+$(MAKE) --no-print-directory $(patsubst template,kernel-template,$(MAKECMDGOALS))
$(filter-out $(firstword $(MAKECMDGOALS)),$(MAKECMDGOALS)):
	@:
else
-include ./common.mk

$(BINDIR)/sdk/%.c.o: $(SDKDIR)/src/%.c
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(CC) -c $(INCLUDE) $(CFLAGS) $(EXTRA_CFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

$(BINDIR)/freertos/%.c.o: $(RTOSDIR)/%.c
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(CC) -c $(INCLUDE) $(CFLAGS) $(EXTRA_CFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

$(BINDIR)/freertos/%.S.o: $(RTOSDIR)/%.S
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(AS) -c $(INCLUDE) $(ASMFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

$(BINDIR)/port/%.c.o: $(PORTDIR)/%.c
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(CC) -c $(INCLUDE) $(CFLAGS) $(EXTRA_CFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

$(BINDIR)/port/%.S.o: $(PORTDIR)/%.S
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(AS) -c $(INCLUDE) $(ASMFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

-include $(SDK_OBJ:.o=.d) $(RTOS_OBJ:.o=.d) $(PORT_OBJ:.o=.d)

$(FWDIR)/libc.a $(FWDIR)/libm.a:
	$(VV)cp "$$($(CC) $(MFLAGS) -print-file-name=$(notdir $@))" $@

CREATE_TEMPLATE_ARGS=--system "./**/*"
CREATE_TEMPLATE_ARGS+=--user "src/main.{cpp,c,cc}" --user "include/main.{hpp,h,hh}" --user "Makefile" --user ".gitignore"
CREATE_TEMPLATE_ARGS+=--target v5
CREATE_TEMPLATE_ARGS+=--output bin/monolith.bin --cold_output bin/cold.package.bin --hot_output bin/hot.package.bin --cold_addr 58720256 --hot_addr 125829120

.PHONY: kernel-template
kernel-template: clean-template library $(FWDIR)/libc.a $(FWDIR)/libm.a
	$(VV)mkdir -p $(TEMPLATE_DIR)
	@echo "Moving template files to $(TEMPLATE_DIR)"
	$Dfor file in $(TEMPLATE_FILES); do mkdir -p "$(TEMPLATE_DIR)/$$(dirname "$$file")" && cp "$$file" "$(TEMPLATE_DIR)/$$file" || exit 1; done
	$(VV)mkdir -p $(TEMPLATE_DIR)/firmware
	$Dcp $(LIBAR) $(TEMPLATE_DIR)/firmware
	$Dcp $(ROOT)/template-Makefile $(TEMPLATE_DIR)/Makefile
	$Dmv $(TEMPLATE_DIR)/template-gitignore $(TEMPLATE_DIR)/.gitignore
	@echo "Creating template"
	$D$(PROS_CLI) c create-template $(TEMPLATE_DIR) kernel $(VERSION) $(CREATE_TEMPLATE_ARGS)
endif
