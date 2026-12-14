# IRONMix — build entry points for the VCV Rack plugin and its panel.
#
#   make vcv           build vcv-plugin/plugin.{dll,so,dylib}
#   make vcv-install   build and install into Rack's user plugin folder
#   make vcv-dist      package the .vcvplugin
#   make vcv-panel     regenerate the Rack panel + widget layout from
#                      Panel/IRONMix-Panel.svg (needs Inkscape)
#   make vcv-clean
#
# The panel is generated, but the result is committed, so `make vcv` does not
# need Inkscape. Run `make vcv-panel` after editing the panel SVG.
#
# Rack SDK: set RACK_DIR (absolute path), or keep a Rack-SDK checkout at
# ../../Rack-SDK from this repository.
#
# Windows: Rack's plugin.mk is POSIX make and needs msys2's sh, mingw64 g++ and
# jq. As in AlloyPlatform/ForgeSeries, probe for msys2 and run under its shell;
# override MSYS=D:/msys64 if it lives elsewhere.

MSYS ?= C:/msys64
WIN_SH := $(wildcard $(MSYS)/usr/bin/sh.exe)
ifneq ($(WIN_SH),)
  SHELL := $(WIN_SH)
  .SHELLFLAGS := -c
  export PATH := $(MSYS)/usr/bin:$(MSYS)/mingw64/bin:$(PATH)
endif

PYTHON ?= python
RACK_ARG = $(if $(RACK_DIR),RACK_DIR=$(subst \,/,$(RACK_DIR)),)

.DEFAULT_GOAL := help
.PHONY: help vcv vcv-install vcv-dist vcv-clean vcv-panel print-plugins-dir

help:
	@echo "make vcv | vcv-install | vcv-dist | vcv-clean | vcv-panel | print-plugins-dir"

vcv:
	$(MAKE) -C vcv-plugin $(RACK_ARG)

vcv-install:
	$(MAKE) -C vcv-plugin install $(RACK_ARG)

vcv-dist:
	$(MAKE) -C vcv-plugin dist $(RACK_ARG)

vcv-clean:
	$(MAKE) -C vcv-plugin clean $(RACK_ARG)

vcv-panel:
	$(PYTHON) tools/make_vcv_panel.py

print-plugins-dir:
	@$(MAKE) --no-print-directory -C vcv-plugin print-plugins-dir $(RACK_ARG)
