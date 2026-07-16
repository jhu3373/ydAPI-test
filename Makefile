SHELL := /bin/bash

CXX := g++
CXXFLAGS := -g -std=c++11 -Wall
LDFLAGS := -lpthread -lrt -ldl
SRC_DIR := cpp
BIN_DIR := bin

SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
PROGRAMS := $(patsubst $(SRC_DIR)/%.cpp,$(BIN_DIR)/%,$(SOURCES))

.PHONY: all clean
all: $(PROGRAMS)

$(BIN_DIR)/%: $(SRC_DIR)/%.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@ $(call libflags,$<) $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $@

clean:
	rm -rf $(BIN_DIR)/*

# Map source files to library directories by system version
libflags = $(if $(call has502,$1),-Llib/502 -l:yd.so,$(if $(call has500,$1),-Llib/500 -l:yd.so,$(if $(call has486,$1),-Llib/486 -l:yd.so,$(if $(call has486_75,$1),-Llib/486_75 -l:yd.so,))))

has502 = $(filter %test_502.cpp %test_info_cash.cpp %test_select.cpp,$(notdir $1))
has500 = $(filter %test_change_password.cpp %test_info.cpp %test_latency.cpp,$(notdir $1))
has486 = $(filter %test_quick_cancel.cpp %test_raw_protocol.cpp,$(notdir $1))
has486_75 = $(filter %test.cpp %test20251209.cpp,$(notdir $1))
