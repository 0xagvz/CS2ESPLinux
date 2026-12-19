CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic
QT_MODULES ?= Qt6Quick Qt6Qml

QT_LOCAL_DEVEL ?= $(HOME)/.local/qt6-devel/usr
ifneq ($(wildcard $(QT_LOCAL_DEVEL)/lib64/pkgconfig/Qt6Quick.pc),)
PKG_CONFIG_PATH := $(QT_LOCAL_DEVEL)/lib64/pkgconfig$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
endif
export PKG_CONFIG_PATH

QT_CFLAGS := $(shell pkg-config --cflags $(QT_MODULES))
QT_LIBS := $(shell pkg-config --libs $(QT_MODULES))
ifneq ($(wildcard $(QT_LOCAL_DEVEL)/lib64/libLayerShellQtInterface.so),)
RPATH_FLAGS := -Wl,--disable-new-dtags -Wl,-rpath,$(QT_LOCAL_DEVEL)/lib64
endif
TARGET ?= MemoryCleaner # Silly name
SOURCES := main.cpp core/cs2_core.cpp esp/esp.cpp
HEADERS := core/cs2_core.h core/player.h esp/esp.h

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(QT_CFLAGS) $(SOURCES) -o $@ $(QT_LIBS) $(LDFLAGS) $(RPATH_FLAGS)

clean:
	rm -f $(TARGET)
