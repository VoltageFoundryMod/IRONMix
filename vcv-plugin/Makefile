# VCV Rack 2 plugin for IRONMix. Build from the repository root (`make vcv`),
# which finds msys2 on Windows; `make -C vcv-plugin` works where the Rack
# toolchain is already on PATH.

# Rack SDK: the RACK_DIR environment variable, else a checkout two levels up
# from the repository (…/projects/Rack-SDK beside …/projects/Music/IRONMix).
RACK_DIR ?= ../../../Rack-SDK

SOURCES += $(wildcard src/*.cpp)

# res/IRONMix.svg and src/PanelLayout.hpp are generated from
# ../Panel/IRONMix-Panel.svg by ../tools/make_vcv_panel.py (`make vcv-panel`).
DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk

# Rack SDK injects a Clang-only warning flag that GCC (MSYS2 g++) does not recognize.
CXXFLAGS := $(filter-out -Wno-vla-extension,$(CXXFLAGS))

-include $(SOURCES:%=build/%.d)

.PHONY: print-plugins-dir
print-plugins-dir:
	@echo "$(PLUGINS_DIR)"
