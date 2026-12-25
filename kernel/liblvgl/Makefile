################################################################################
######################### User configurable parameters #########################
# filename extensions
CEXTS:=c
ASMEXTS:=s S
CXXEXTS:=cpp c++ cc

# probably shouldn't modify these, but you may need them below
ROOT=.
KERNELDIR=$(ROOT)/..
FWDIR:=$(ROOT)/firmware
BINDIR=$(ROOT)/bin
SRCDIR=$(ROOT)/src
LVGLDIR=$(ROOT)/lvgl
OVERLAYDIR=$(ROOT)/include
INCDIR=$(BINDIR)/include
EXTRA_INCDIR=$(KERNELDIR)/include

C_STANDARD=gnu2x
CXX_STANDARD=gnu++23

WARNFLAGS+=
EXTRA_CFLAGS=-Wall -Wpedantic
EXTRA_CXXFLAGS=-Wall -Wpedantic

.DEFAULT_GOAL=library
USE_PACKAGE:=0

# Set this to 1 to add additional rules to compile your project as a PROS library template
IS_LIBRARY:=1
LIBNAME:=liblvgl
VERSION=$(shell cat $(ROOT)/version)
SUPPORTED_KERNELS:=>=4.2.0
LVGL_VERSION=$(subst ., ,$(firstword $(subst +, ,$(VERSION))))

LVGL_EXCLUDED_SRC=$(LVGLDIR)/src/libs/fsdrv/lv_fs_stdio.c
LVGL_SRC=$(filter-out $(LVGL_EXCLUDED_SRC),$(call rwildcard,$(LVGLDIR)/src/,*.c) $(call rwildcard,$(LVGLDIR)/src/,*.cpp))
LVGL_OBJ=$(patsubst $(LVGLDIR)/src/%,$(BINDIR)/lvgl/%.o,$(LVGL_SRC))

LVGL_HEADERS=$(patsubst $(LVGLDIR)/src/%,%,$(call rwildcard,$(LVGLDIR)/src/,*.h))
OVERLAY_HEADERS=$(patsubst $(OVERLAYDIR)/liblvgl/%,%,$(wildcard $(OVERLAYDIR)/liblvgl/*.h $(OVERLAYDIR)/liblvgl/*.hpp))
STAGED_HEADERS=$(addprefix $(INCDIR)/liblvgl/,$(sort $(LVGL_HEADERS) $(OVERLAY_HEADERS) lvgl.h lv_version.h))

EXTRA_LIB_DEPS=$(LVGL_OBJ)

################################################################################
################################################################################
########## Nothing below this line should be edited by typical users ###########
ifneq ($(filter template,$(MAKECMDGOALS)),)
TEMPLATE_GOAL=liblvgl-template
include $(KERNELDIR)/template-goal.mk
else
-include $(KERNELDIR)/common.mk

$(INCDIR)/liblvgl/lvgl.h: $(LVGLDIR)/lvgl.h
	$(VV)mkdir -p $(dir $@)
	$(VV)sed -e 's|^\(#[[:space:]]*include[[:space:]]*"\)src/|\1liblvgl/|' -e '/lv_api_map_v8\.h/d' $< > $@

$(INCDIR)/liblvgl/lv_version.h: $(LVGLDIR)/lv_version.h $(ROOT)/version
	$(VV)mkdir -p $(dir $@)
	$(VV)sed -e 's|^\(#define LVGL_VERSION_MAJOR\).*|\1 $(word 1,$(LVGL_VERSION))|' \
		-e 's|^\(#define LVGL_VERSION_MINOR\).*|\1 $(word 2,$(LVGL_VERSION))|' \
		-e 's|^\(#define LVGL_VERSION_PATCH\).*|\1 $(word 3,$(LVGL_VERSION))|' \
		-e 's|^\(#define LVGL_VERSION_INFO\).*|\1 ""|' $< > $@

$(addprefix $(INCDIR)/liblvgl/,$(OVERLAY_HEADERS)): $(INCDIR)/liblvgl/%: $(OVERLAYDIR)/liblvgl/%
	$(VV)mkdir -p $(dir $@)
	$(VV)cp $< $@

$(INCDIR)/liblvgl/%.h: $(LVGLDIR)/src/%.h
	$(VV)mkdir -p $(dir $@)
	$(VV)sed -e 's|^\(#[[:space:]]*include[[:space:]]*"\)\(\.\./\)*lvgl\.h"|\1liblvgl/lvgl.h"|' $< > $@

.PHONY: headers
headers: $(STAGED_HEADERS)

$(call GETALLOBJ,$(EXCLUDE_SRC_FROM_LIB)): $(STAGED_HEADERS)

$(BINDIR)/lvgl/display/lv_display.c.o: CFLAGS+=-include $(SRCDIR)/display_link.h
$(BINDIR)/lvgl/display/lv_display.c.o: $(SRCDIR)/display_link.h

$(BINDIR)/lvgl/%.c.o: $(LVGLDIR)/src/%.c
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(CC) -c -iquote"$(OVERLAYDIR)/liblvgl" $(CFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

$(BINDIR)/lvgl/%.cpp.o: $(LVGLDIR)/src/%.cpp
	$(VV)mkdir -p $(dir $@)
	$(call test_output_2,Compiled $< ,$(CXX) -c -iquote"$(OVERLAYDIR)/liblvgl" $(CXXFLAGS) -MMD -MP -o $@ $<,$(OK_STRING))

-include $(LVGL_OBJ:.o=.d)

.PHONY: liblvgl-template
liblvgl-template: clean-template library headers
	$(VV)mkdir -p $(TEMPLATE_DIR)/include $(TEMPLATE_DIR)/firmware
	@echo "Moving template files to $(TEMPLATE_DIR)"
	$Dcp -R $(INCDIR)/liblvgl $(TEMPLATE_DIR)/include
	$Dcp $(LIBAR) $(TEMPLATE_DIR)/firmware
	@echo "Creating template"
	$D$(PROS_CLI) c create-template $(TEMPLATE_DIR) $(LIBNAME) $(VERSION) --system "./**/*" --target v5 --kernels "$(SUPPORTED_KERNELS)"
endif
