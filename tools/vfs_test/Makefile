# Run by hand after building the core:
#
#   make -C tools/vfs_test check
#   make -C tools/vfs_test check SET=<set name> SET_DIR=<dir holding <set>.zip>
#
# Windows (MSYS2 MINGW64): the same; CORE defaults to the DLL there.
CC      ?= cc
CFLAGS  ?= -O1 -g -Wall -std=c89 -D_DEFAULT_SOURCE
ROOT    := ../..
SCRATCH ?= vfs_test_scratch

ifeq ($(OS),Windows_NT)
TARGET := vfs_test.exe
CORE   ?= $(ROOT)/mame2003_plus_libretro.dll
LIBS   :=
else
TARGET := vfs_test
CORE   ?= $(ROOT)/mame2003_plus_libretro.so
LIBS   := -ldl
endif

all: $(TARGET)

$(TARGET): vfs_test.c
	$(CC) $(CFLAGS) -I$(ROOT)/src/libretro-common/include -o $@ $< $(LIBS)

check: $(TARGET)
	@mkdir -p $(SCRATCH)
	./$(TARGET) $(CORE) $(SCRATCH)
ifneq ($(SET),)
	./$(TARGET) $(CORE) $(SCRATCH) $(SET) $(SET_DIR)
endif
	@rm -rf $(SCRATCH)

clean:
	rm -rf $(TARGET) $(SCRATCH)

.PHONY: all check clean
