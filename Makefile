CXX ?= c++
CC ?= cc
OUT ?= libexec/$(shell uname -m)
MOC ?= $(shell pkg-config --variable=libexecdir Qt6Core)/moc
SCANNER ?= wayland-scanner
QT := Qt6Core Qt6Gui Qt6Qml Qt6Quick Qt6Network
QCFLAGS ?= $(shell pkg-config --cflags $(QT))
QLIBS ?= $(shell pkg-config --libs $(QT))
WCFLAGS ?= $(shell pkg-config --cflags wayland-client xkbcommon)
WLIBS ?= $(shell pkg-config --libs wayland-client xkbcommon)
PROTO = virtual-keyboard-unstable-v1 wlr-virtual-pointer-unstable-v1
GEN = $(addprefix $(OUT)/,$(PROTO))
CFLAGS += -Wall -Wextra -O2 -fPIC -I$(OUT)
CXXFLAGS += $(CFLAGS) -std=c++17 $(QCFLAGS) -Inative
.PHONY: all clean
all: $(OUT)/keyboard $(OUT)/host
$(OUT):
	mkdir -p $@
$(OUT)/%.h: protocols/%.xml | $(OUT)
	$(SCANNER) client-header $< $@
$(OUT)/%.c: protocols/%.xml | $(OUT)
	$(SCANNER) private-code $< $@
$(OUT)/%.o: $(OUT)/%.c
	$(CC) $(CFLAGS) $(WCFLAGS) -c $< -o $@
$(OUT)/input.o: native/input.c $(addsuffix .h,$(GEN))
	$(CC) $(CFLAGS) $(WCFLAGS) -c $< -o $@
$(OUT)/%.moc: native/%.cpp | $(OUT)
	$(MOC) $< -o $@
$(OUT)/keyboard: native/keyboard.cpp native/common.h $(OUT)/keyboard.moc
	$(CXX) $(CXXFLAGS) $< -o $@ $(QLIBS)
$(OUT)/host: native/host.cpp native/common.h $(OUT)/host.moc $(OUT)/input.o $(addsuffix .o,$(GEN))
	$(CXX) $(CXXFLAGS) $< $(filter %.o,$^) -o $@ $(QLIBS) $(WLIBS)
clean:
	rm -f $(addsuffix .o,$(GEN)) $(addsuffix .h,$(GEN)) $(OUT)/host.moc $(OUT)/keyboard.moc $(OUT)/input.o $(OUT)/host $(OUT)/keyboard $(OUT)/test-host $(OUT)/test-keyboard
TESTFLAGS ?= $(shell pkg-config --cflags --libs Qt6Test)
.PHONY: tests controller
controller: $(OUT)/keyboard
tests: $(OUT)/test-host $(OUT)/test-keyboard
$(OUT)/test-host: tests/host.cpp native/host.cpp native/common.h $(OUT)/host.moc $(OUT)/input.o $(addsuffix .o,$(GEN))
	$(CXX) $(CXXFLAGS) $< $(filter %.o,$^) -o $@ $(QLIBS) $(WLIBS)
$(OUT)/test-keyboard: tests/drive.cpp native/keyboard.cpp native/common.h $(OUT)/keyboard.moc
	$(CXX) $(CXXFLAGS) $< -o $@ $(QLIBS) $(TESTFLAGS)
