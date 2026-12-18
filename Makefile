CXX ?= g++

EXTRA_FLAGS =
VERSION_HEADER = .build/PluginVersion.hpp
VERSION_SCRIPT = scripts/generate-plugin-version.sh

ifeq ($(CXX),g++)
    EXTRA_FLAGS += -fno-gnu-unique
endif

.PHONY: all clean FORCE

LUA_PKG := $(shell pkg-config --exists lua && echo lua || echo lua5.4)

all: $(VERSION_HEADER)
	$(CXX) -shared -fPIC $(EXTRA_FLAGS) -I.build main.cpp Config.cpp DropIndicator.cpp OverviewGesture.cpp OverviewManager.cpp OverviewRender.cpp Window.cpp stackOverview.cpp -o stackoverview.so -g `pkg-config --cflags pixman-1 libdrm hyprland pangocairo libinput libudev wayland-server xkbcommon $(LUA_PKG)` -std=c++2b -Wno-narrowing

$(VERSION_HEADER): FORCE $(VERSION_SCRIPT)
	sh $(VERSION_SCRIPT) $@ .

FORCE:

clean:
	rm -f ./stackoverview.so $(VERSION_HEADER)
