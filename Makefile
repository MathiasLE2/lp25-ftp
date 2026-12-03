CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -std=c11 -g -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L
CFLAGS  += -Isrc -MMD -MP
LDLIBS_SERVEUR = -lz
LDLIBS_CLIENT = -lz -lncurses

BUILD   = build
COMMON  = $(wildcard src/commun/*.c src/reseau/*.c src/transfert/*.c)
SERVEUR  = $(wildcard src/serveur/*.c)
CLIENT  = $(wildcard src/client/*.c)

COMMON_OBJ = $(COMMON:src/%.c=$(BUILD)/%.o)
SERVEUR_OBJ = $(SERVEUR:src/%.c=$(BUILD)/%.o)
CLIENT_OBJ = $(CLIENT:src/%.c=$(BUILD)/%.o)

.PHONY: all clean format

all: serveur_ftp client_ftp

serveur_ftp: $(COMMON_OBJ) $(SERVEUR_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS_SERVEUR)

client_ftp: $(COMMON_OBJ) $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS_CLIENT)

$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

format:
	clang-format -i src/*/*.h src/*/*.c

clean:
	rm -rf $(BUILD) serveur_ftp client_ftp

-include $(COMMON_OBJ:.o=.d) $(SERVEUR_OBJ:.o=.d) $(CLIENT_OBJ:.o=.d)
