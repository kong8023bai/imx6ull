#
# Makefile
#   构建根：lv_port_linux_frame_buffer
#   目标：i.MX6ULL（arm-linux-gnueabihf）
#

CC = arm-linux-gnueabihf-gcc

LVGL_DIR_NAME ?= lvgl
LVGL_DIR ?= ${shell pwd}

# 业务工程路径
PROJ ?= /home/linux/20261009/project

CFLAGS += -O3 -g0 \
          -I$(LVGL_DIR)/ \
          -I$(PROJ)/include \
          -I$(PROJ)/include/src \
          -I$(PROJ)/lib/sqlite3/include \
          -Wall -std=gnu99 -D_DEFAULT_SOURCE \
          -DNO_STANDALONE_MAIN \
          -DWITH_LVGL

LDFLAGS += -lm -lpthread -lrt \
           -L$(PROJ)/lib/sqlite3/lib -lsqlite3 -ldl \
           -L$(PROJ)/lib/build/output -lpaho-mqtt3c

BIN = demo

MAINSRC = ./main.c

include $(LVGL_DIR)/lvgl/lvgl.mk
include $(LVGL_DIR)/lv_drivers/lv_drivers.mk

CSRCS += $(LVGL_DIR)/mouse_cursor_icon.c

CSRCS += $(wildcard $(LVGL_DIR)/ui/*.c)
CSRCS += $(wildcard $(LVGL_DIR)/ui/components/*.c)
CSRCS += $(wildcard $(LVGL_DIR)/ui/screens/*.c)
CSRCS += $(wildcard $(LVGL_DIR)/ui/fonts/*.c)

# 业务源码：逐个点名，不用通配（否则 mqtt.c / mysqlite.c 会被拽进来）
PROJ_SRCS = $(PROJ)/src/main.c      \
            $(PROJ)/src/mylink.c    \
            $(PROJ)/src/linkqueue.c \
            $(PROJ)/src/mailbox.c   \
            $(PROJ)/src/collect.c   \
            $(PROJ)/src/ds_imu.c   \
            $(PROJ)/src/card.c      \
            $(PROJ)/src/db.c        \
            $(PROJ)/src/ctl.c       \
            $(PROJ)/src/inv_mock.c  \
            $(PROJ)/src/mqtt.c

OBJEXT ?= .o

AOBJS = $(ASRCS:.S=$(OBJEXT))
COBJS = $(CSRCS:.c=$(OBJEXT))
POBJS = $(patsubst $(PROJ)/src/%.c,proj_obj/%.o,$(PROJ_SRCS))

MAINOBJ = $(MAINSRC:.c=$(OBJEXT))

SRCS = $(ASRCS) $(CSRCS) $(MAINSRC)
OBJS = $(AOBJS) $(COBJS)

.PHONY: all default clean

all: default

%.o: %.c
	@$(CC) $(CFLAGS) -c $< -o $@
	@echo "CC $<"

proj_obj/%.o: $(PROJ)/src/%.c
	@mkdir -p proj_obj
	@$(CC) $(CFLAGS) -c $< -o $@
	@echo "CC $<"

default: $(AOBJS) $(COBJS) $(POBJS) $(MAINOBJ)
	$(CC) -o $(BIN) $(MAINOBJ) $(AOBJS) $(COBJS) $(POBJS) $(LDFLAGS)

clean:
	rm -f $(BIN) $(AOBJS) $(COBJS) $(MAINOBJ) $(POBJS)
	rm -rf proj_obj