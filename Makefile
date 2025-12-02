# Cross-compile for Windows (x86_64) using mingw-w64 on macOS/Linux
# Usage:
#   make            # builds cannaWorkStation.exe
#   make clean

CXX := x86_64-w64-mingw32-g++
WINDRES ?= x86_64-w64-mingw32-windres
SRCDIR := src
CALCDIR := src/calculators
RESDIR := res
SOURCES := \
	$(SRCDIR)/main.cpp \
	$(SRCDIR)/ui.cpp \
	$(SRCDIR)/utils.cpp \
	$(SRCDIR)/theme.cpp \
	$(SRCDIR)/calc_windows.cpp \
	$(wildcard $(CALCDIR)/*.cpp)
TARGET := cannaWorkStation.exe
CXXFLAGS := -std=c++17 -O2 -municode
LDFLAGS := -mwindows
LIBS := -lcomctl32 -lcomdlg32 -lshlwapi -static-libgcc -static-libstdc++ -static

# Resource compilation (always include RC to embed CSV). Define APPICON if icon exists.
ICON := $(RESDIR)/app.ico
RCFILE := $(RESDIR)/app.rc
RESOBJ := $(RESDIR)/app.o

RCDEFS :=
ifneq (,$(wildcard $(ICON)))
RCDEFS += -DAPPICON
endif

all: $(TARGET)

$(TARGET): $(SOURCES) $(RESOBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES) $(RESOBJ) $(LDFLAGS) $(LIBS)

$(RESOBJ): $(RCFILE)
	$(WINDRES) -i $(RCFILE) -o $(RESOBJ) -I $(RESDIR) $(RCDEFS) -O coff

clean:
	rm -f $(TARGET)
	rm -f $(RESOBJ)

.PHONY: all clean
