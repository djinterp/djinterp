#*******************************************************************************
# djinterp [wasm]                                                        wasm.mk
#
# The wasm32 kit for make: what build.sh does, as variables and the
# archive's rules. Every flag is flags.txt's, and the only imports a link
# allows are imports.txt's.
#   A makefile includes it, then compiles its own objects with
# $(DJINTERP_WASM_CFLAGS) and links them with the archive and
# $(DJINTERP_WASM_LDFLAGS):
#     include $(DJINTERP_ROOT)/build/wasm/wasm.mk
#     main.wasm: main.o $(DJINTERP_WASM_LIBC)
#             $(DJINTERP_WASM_LD) $(DJINTERP_WASM_LDFLAGS) $^ -o $@
#     main.o: main.c
#             $(DJINTERP_WASM_CC) $(DJINTERP_WASM_CFLAGS) -c $< -o $@
# The flags hold the tree's paths as they are, so a tree whose path holds a
# space cannot be built this way.
#
#   set:     DJINTERP_WASM_OUT     where the archive and its objects go
#                                  (default: out/wasm)
#            DJINTERP_WASM_CC      clang, with the wasm32 target
#            DJINTERP_WASM_AR      llvm-ar
#            DJINTERP_WASM_LD      wasm-ld
#            DJINTERP_WASM_LIBC_FLAGS
#                                  the library's sources compiled with these
#                                  too, as -DD_CFG_WASM_HEAP_MAX=N
#   gives:   DJINTERP_WASM_CFLAGS, DJINTERP_WASM_LDFLAGS, and
#            DJINTERP_WASM_LIBC, the archive, with the rules that build it
#   needs:   GNU make, awk, and python3, which finds re_std
#            (scripts/ci/re_std_root.py)
#
#
# path:      /build/wasm/wasm.mk
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
#                                                            revised: 2026.11.30
#*******************************************************************************

DJINTERP_WASM_DIR  := $(patsubst %/,%, \
                      $(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
DJINTERP_WASM_TREE := $(abspath $(DJINTERP_WASM_DIR)/../..)
DJINTERP_WASM_LIBC_INC := \
    $(DJINTERP_WASM_TREE)/inc/djinterp/modules/wasm/c/libc
DJINTERP_WASM_LIBC_SRC := \
    $(DJINTERP_WASM_TREE)/src/djinterp/modules/wasm/c/libc

# re_std's include folder: the checkout RE_STD_ROOT names, or the pinned copy
DJINTERP_WASM_RE_STD := $(shell python3 -I \
                        $(DJINTERP_WASM_TREE)/scripts/ci/re_std_root.py --include)
ifeq ($(DJINTERP_WASM_RE_STD),)
    $(error wasm.mk: re_std is not to be had: scripts/ci/re_std_root.py)
endif

DJINTERP_WASM_OUT  ?= out/wasm
DJINTERP_WASM_CC   ?= clang
DJINTERP_WASM_AR   ?= llvm-ar
DJINTERP_WASM_LD   ?= wasm-ld
DJINTERP_WASM_LIBC_FLAGS ?=

# flags.txt's flags of one kind ($(1): compile or link), a carriage return
# and the comments left out; awk is given '#' as \043, since make passes
# a \# through whole, which gawk and nawk warn of
djinterp_wasm_flags = $(shell awk '{ sub(/\r$$/, "") } \
    /^[ \t]*(\043|$$)/ { next } $$1 == "$(1)" { print $$2 }' \
    $(DJINTERP_WASM_DIR)/flags.txt)

DJINTERP_WASM_CFLAGS  := $(call djinterp_wasm_flags,compile) \
                         -isystem $(DJINTERP_WASM_LIBC_INC) \
                         -isystem $(DJINTERP_WASM_TREE)/inc \
                         -isystem $(DJINTERP_WASM_RE_STD)
DJINTERP_WASM_LDFLAGS := $(call djinterp_wasm_flags,link) \
                         --allow-undefined-file=$(DJINTERP_WASM_DIR)/imports.txt

DJINTERP_WASM_LIBC_SOURCES := $(sort \
                              $(wildcard $(DJINTERP_WASM_LIBC_SRC)/*.c))
DJINTERP_WASM_LIBC_HEADERS := $(wildcard \
                              $(DJINTERP_WASM_LIBC_INC)/*.h \
                              $(DJINTERP_WASM_LIBC_INC)/*/*.h \
                              $(DJINTERP_WASM_LIBC_SRC)/*.h)
DJINTERP_WASM_LIBC_OBJECTS := $(patsubst $(DJINTERP_WASM_LIBC_SRC)/%.c, \
                                         $(DJINTERP_WASM_OUT)/obj/libc_%.o, \
                                         $(DJINTERP_WASM_LIBC_SOURCES))
DJINTERP_WASM_LIBC         := $(DJINTERP_WASM_OUT)/libdjinterp_wasm_libc.a

# the includer's default goal stays its own: these rules do not take it
djinterp_wasm_goal := $(.DEFAULT_GOAL)

$(DJINTERP_WASM_OUT)/obj/libc_%.o: $(DJINTERP_WASM_LIBC_SRC)/%.c \
                                   $(DJINTERP_WASM_LIBC_HEADERS) \
                                   $(DJINTERP_WASM_DIR)/flags.txt
	@mkdir -p $(@D)
	$(DJINTERP_WASM_CC) $(DJINTERP_WASM_CFLAGS) $(DJINTERP_WASM_LIBC_FLAGS) \
	    -c $< -o $@

$(DJINTERP_WASM_LIBC): $(DJINTERP_WASM_LIBC_OBJECTS)
	@rm -f $@
	$(DJINTERP_WASM_AR) rcs $@ $^

.DEFAULT_GOAL := $(djinterp_wasm_goal)
