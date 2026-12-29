CXX ?= c++
CC ?= cc
ARCH ?= $(shell uname -m)
BACKEND ?= cpp
ifeq ($(BACKEND),blood)
OUT ?= out/$(ARCH)
BLOOD ?= blood
BLOOD_CPU ?= generic
BACKEND_DEPS = $(OUT)/libtablet.a $(OUT)/tablet.h
BACKEND_LIBS = $(OUT)/libtablet.a -ldl -lpthread -lm
CXXFLAGS += -DKEYBOARD_BLOOD
else ifeq ($(BACKEND),fast)
OUT ?= out/fast-$(ARCH)
BACKEND_DEPS = native/charconv.h
CXXFLAGS += -DKEYBOARD_CHARCONV
else ifeq ($(BACKEND),cpp)
OUT ?= libexec/$(ARCH)
else
$(error BACKEND must be cpp, fast or blood)
endif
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
$(OUT)/keyboard: native/keyboard.cpp native/common.h native/backend.h $(BACKEND_DEPS) $(OUT)/keyboard.moc
	$(CXX) $(CXXFLAGS) $< -o $@ $(BACKEND_LIBS) $(QLIBS)
$(OUT)/host: native/host.cpp native/common.h native/backend.h $(BACKEND_DEPS) $(OUT)/host.moc $(OUT)/input.o $(addsuffix .o,$(GEN))
	$(CXX) $(CXXFLAGS) $< $(filter %.o,$^) -o $@ $(BACKEND_LIBS) $(QLIBS) $(WLIBS)
clean:
	rm -f $(OUT)/wire-test $(OUT)/libtablet.a $(OUT)/tablet.h
	rm -f $(addsuffix .o,$(GEN)) $(addsuffix .h,$(GEN)) $(OUT)/host.moc $(OUT)/keyboard.moc $(OUT)/input.o $(OUT)/host $(OUT)/keyboard $(OUT)/test-host $(OUT)/test-keyboard
TESTFLAGS ?= $(shell pkg-config --cflags --libs Qt6Test)
.PHONY: tests controller
controller: $(OUT)/keyboard
tests: $(OUT)/test-host $(OUT)/test-keyboard
$(OUT)/test-host: tests/host.cpp native/host.cpp native/common.h native/backend.h $(BACKEND_DEPS) $(OUT)/host.moc $(OUT)/input.o $(addsuffix .o,$(GEN))
	$(CXX) $(CXXFLAGS) $< $(filter %.o,$^) -o $@ $(BACKEND_LIBS) $(QLIBS) $(WLIBS)
$(OUT)/test-keyboard: tests/drive.cpp native/keyboard.cpp native/common.h native/backend.h $(BACKEND_DEPS) $(OUT)/keyboard.moc
	$(CXX) $(CXXFLAGS) $< -o $@ $(BACKEND_LIBS) $(QLIBS) $(TESTFLAGS)

$(OUT)/libtablet.a $(OUT)/tablet.h &: $(wildcard blood/*.blood) | $(OUT)
	cd blood && BLOOD_CPU=$(BLOOD_CPU) $(BLOOD) build tablet --offline --release --emit staticlib $(BLOOD_FLAGS) --emit-header $(abspath $(OUT))/tablet.h -o $(abspath $(OUT))/libtablet.a

$(OUT)/wire-test: tests/wire.cpp native/backend.h $(BACKEND_DEPS) | $(OUT)
	$(CXX) $(CXXFLAGS) $< -o $@ $(BACKEND_LIBS) $(QLIBS)
.PHONY: wire-test
wire-test: $(OUT)/wire-test
	$(OUT)/wire-test

.PHONY: bench
bench:
	$(MAKE) BACKEND=cpp OUT=out/cpp out/cpp/wire-test
	$(MAKE) BACKEND=fast OUT=out/fast-$(ARCH) out/fast-$(ARCH)/wire-test
	$(MAKE) BACKEND=blood OUT=out/$(ARCH) out/$(ARCH)/wire-test
	python3 tests/bench.py
