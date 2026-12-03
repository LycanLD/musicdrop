NANOSYNC ?= /home/lumi/Documents/LeUnBrick/LeUnBrIck/nano7-untethered/music-sync
CSRC     := $(NANOSYNC)/csrc
TP       := $(NANOSYNC)/third_party
HASHAB   := $(NANOSYNC)/hashab

APP_NAME := musicdrop
SRCS     := musicdrop.c syscalls.c mini_fmt.c \
            $(CSRC)/ns_manifest.c $(CSRC)/ns_lib.c $(CSRC)/ns_playlist.c \
            $(CSRC)/ns_cache.c $(CSRC)/ns_tags.c $(CSRC)/ns_art.c \
            $(CSRC)/ns_util.c $(CSRC)/ns_sha1.c $(CSRC)/ns_schema.c \
            $(CSRC)/ns_jpeg.c $(CSRC)/ns_png.c $(TP)/miniz/miniz.c \
            $(CSRC)/ns_sqlmem.c $(CSRC)/ns_fs_nano.c $(CSRC)/ns_port_nano.c \
            $(TP)/sqlite/sqlite3.c \
            $(HASHAB)/calcHashAB.c $(HASHAB)/cipher.c $(HASHAB)/cipher_tables.c \
            $(HASHAB)/edonr.c $(HASHAB)/expand.c $(HASHAB)/hash.c $(HASHAB)/reduce.c

LV_SURFACE := 1
EXTRA_CFLAGS += -I$(CSRC) -I$(TP) -I$(TP)/sqlite -I$(TP)/miniz -I$(HASHAB) \
                -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS \
                -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_MALLOC -DNDEBUG \
                -DSQLITE_OS_OTHER=1 -DSQLITE_THREADSAFE=0 \
                -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_DEFAULT_MEMSTATUS=0 \
                -DSQLITE_OMIT_DEPRECATED -DSQLITE_OMIT_SHARED_CACHE \
                -DSQLITE_OMIT_WAL -DSQLITE_TEMP_STORE=3 \
                -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ZERO_MALLOC \
                -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_OMIT_LOCALTIME \
                -DSQLITE_OMIT_PROGRESS_CALLBACK -DSQLITE_OMIT_AUTHORIZATION \
                -DSQLITE_OMIT_TRACE -DSQLITE_OMIT_UTF16 -DSQLITE_OMIT_COMPLETE \
                -DSQLITE_OMIT_EXPLAIN -DSQLITE_OMIT_JSON -DSQLITE_OMIT_DECLTYPE \
                -DSQLITE_OMIT_GET_TABLE -DSQLITE_OMIT_INCRBLOB \
                -DSQLITE_OMIT_TCL_VARIABLE -DSQLITE_DEFAULT_PAGE_SIZE=4096 \
                -DSQLITE_MAX_MMAP_SIZE=0 -DSQLITE_OMIT_DESERIALIZE_NO \
                -DNS_ART_PNG_MAX_PIXELS=409600 \
                -Wno-implicit-fallthrough -Wno-unused-parameter \
                -Wno-unused-function -Wno-sign-compare

include ../../sdk/hb_app.mk

CFLAGS := $(filter-out -I$(SDK_DIR)/freestanding,$(CFLAGS))
NEWLIB_FLAGS := -mthumb -march=armv7-a -mfloat-abi=soft
LDLIBS := $(shell $(CC) $(NEWLIB_FLAGS) -print-file-name=libm.a) \
          $(shell $(CC) $(NEWLIB_FLAGS) -print-file-name=libc.a) $(LIBGCC)
