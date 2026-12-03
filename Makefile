CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -std=c11 -g -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L
CFLAGS  += -Isrc -MMD -MP
LDLIBS_SERVER = -lz
LDLIBS_CLIENT = -lz -lncurses

BUILD   = build
COMMON  = $(wildcard src/common/*.c src/network/*.c src/transfer/*.c)
SERVER  = $(wildcard src/server/*.c)
CLIENT  = $(wildcard src/client/*.c)

COMMON_OBJ = $(COMMON:src/%.c=$(BUILD)/%.o)
SERVER_OBJ = $(SERVER:src/%.c=$(BUILD)/%.o)
CLIENT_OBJ = $(CLIENT:src/%.c=$(BUILD)/%.o)

.PHONY: all clean format

all: ftp_server ftp_client

ftp_server: $(COMMON_OBJ) $(SERVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS_SERVER)

ftp_client: $(COMMON_OBJ) $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS_CLIENT)

$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

format:
	clang-format -i src/*/*.h src/*/*.c

clean:
	rm -rf $(BUILD) ftp_server ftp_client

-include $(COMMON_OBJ:.o=.d) $(SERVER_OBJ:.o=.d) $(CLIENT_OBJ:.o=.d)
