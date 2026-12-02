# CHLOME PS4 Homebrew build scaffold (OpenOrbis)
TITLE := CHLOME
VERSION := 01.00
TITLE_ID := CHLM00001
CONTENT_ID := IV0000-CHLM00001_00-CHLOMEBROWSER001

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
SRCDIR := src
INTDIR := build
PROJ := chlom
OUT_ELF := $(INTDIR)/$(PROJ).elf
OUT_OELF := $(INTDIR)/$(PROJ).oelf

ifeq ($(strip $(TOOLCHAIN)),)
$(error OO_PS4_TOOLCHAIN is not set. Export it to the OpenOrbis PS4Toolchain directory.)
endif

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
TOOL_HOST := macos
else
TOOL_HOST := linux
endif

CC ?= clang
CXX ?= clang++
LD ?= ld.lld
PKG := $(TOOLCHAIN)/bin/$(TOOL_HOST)
CREATE_FSELF := $(PKG)/create-fself
CREATE_GP4 := $(PKG)/create-gp4
PKGTOOL := $(PKG)/PkgTool.Core

CORE_LIBS := -lc -lkernel -lc++ -lSceLibcInternal -lScePad -lSceUserService -lSceVideoOut -lSceSystemService
# Add only libraries that the source actually uses. Avoid linking every SDK stub.
EXTRA_LIBS ?=

CXXFILES := $(wildcard $(SRCDIR)/*.cpp)
CFILES := $(wildcard $(SRCDIR)/*.c)
OBJS := $(patsubst $(SRCDIR)/%.cpp,$(INTDIR)/%.o,$(CXXFILES)) $(patsubst $(SRCDIR)/%.c,$(INTDIR)/%.o,$(CFILES))

CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include
# CHLOME_PS4_BUILD selects the real OpenOrbis per-library headers in src/platform.h instead
# of the host-check mock headers under tools/hostcheck/ — required for
# every real PS4 compile, see src/platform.h for why.
CXXFLAGS := $(CFLAGS) -isystem $(TOOLCHAIN)/include/c++/v1 -std=c++17 -DCHLOME_PS4_BUILD -D_POSIX_C_SOURCE=200809L
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(CORE_LIBS) --as-needed $(EXTRA_LIBS) --no-as-needed $(TOOLCHAIN)/lib/crt1.o

all: $(CONTENT_ID).pkg

$(INTDIR):
	mkdir -p $(INTDIR)

$(INTDIR)/%.o: $(SRCDIR)/%.cpp | $(INTDIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(INTDIR)/%.o: $(SRCDIR)/%.c | $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<

$(OUT_ELF): $(OBJS)
	$(LD) $(OBJS) -o $(OUT_ELF) $(LDFLAGS)

eboot.bin: $(OUT_ELF)
	$(CREATE_FSELF) -in=$(OUT_ELF) -out=$(OUT_OELF) --eboot "eboot.bin" --paid 0x3800000000000011

sce_sys/param.sfo: Makefile
	$(PKGTOOL) sfo_new $@
	$(PKGTOOL) sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKGTOOL) sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKGTOOL) sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKGTOOL) sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKGTOOL) sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKGTOOL) sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKGTOOL) sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

sce_sys/about/right.sprx:
	@echo "Missing $@."
	@echo "The GitHub Actions workflow stages this file by copying it out of"
	@echo "the installed OpenOrbis toolchain (see .github/workflows/build.yml,"
	@echo "'Stage required package metadata'). For a local build, copy your"
	@echo "own toolchain's right.sprx here yourself, e.g.:"
	@echo "  cp \$$(find \$$OO_PS4_TOOLCHAIN -name right.sprx -print -quit) $@"
	@exit 1

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx
	$(CREATE_GP4) -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(CONTENT_ID).pkg: pkg.gp4
	$(PKGTOOL) pkg_build $< .

# Host-side C++ smoke test: compiles src/*.cpp against the mock PS4 headers
# in tools/hostcheck/ with the system g++ instead of the OpenOrbis clang, so
# obvious logic/syntax errors can be caught on a machine with no PS4 SDK
# installed. This is NOT a PS4 build; see tools/hostcheck/README.md and
# TEST-REPORT.md for exactly what it does and doesn't prove.
hostcheck:
	bash tools/hostcheck/run.sh

clean:
	rm -rf $(INTDIR) eboot.bin pkg.gp4 sce_sys/param.sfo *.pkg build/hostcheck

.PHONY: all clean hostcheck
