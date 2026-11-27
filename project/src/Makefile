ARCH ?= arm

ifeq ($(ARCH),pc)
CC        = gcc
TARGET    = app_pc
DB_CFLAGS =
DB_LIBS   = -lsqlite3
else
CROSS     = arm-linux-gnueabihf-
CC        = $(CROSS)gcc
TARGET    = app
DB_CFLAGS = -I../lib/sqlite3/include
DB_LIBS   = -L../lib/sqlite3/lib -lsqlite3 -ldl
endif

SRCS    = main.c mylink.c linkqueue.c mailbox.c collect.c ds_mock.c card.c db.c ctl.c inv_mock.c
OBJS    = $(SRCS:.c=.o)

CFLAGS  = -g -Wall -O2 -I../include $(DB_CFLAGS)
LDFLAGS = -lpthread -lrt -lm $(DB_LIBS)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) app app_pc show.db show.db-wal show.db-shm