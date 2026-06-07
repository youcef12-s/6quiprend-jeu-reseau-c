CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c17 -O2
INCLUDES = -Iinclude
BIN_DIR = bin

SRCS_COMMON = src/util.c src/regles.c src/io_unix.c src/messages.c src/journal.c
OBJS_COMMON = $(SRCS_COMMON:.c=.o)

all: $(BIN_DIR)/gestionnaire_jeu $(BIN_DIR)/joueur_robot $(BIN_DIR)/joueur_humain

$(BIN_DIR)/gestionnaire_jeu: $(OBJS_COMMON) src/gestionnaire_jeu.o
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS_COMMON) src/gestionnaire_jeu.o -o $@

$(BIN_DIR)/joueur_robot: $(OBJS_COMMON) src/joueur_robot.o
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS_COMMON) src/joueur_robot.o -o $@

$(BIN_DIR)/joueur_humain: $(OBJS_COMMON) src/joueur_humain.o
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS_COMMON) src/joueur_humain.o -o $@

%.o: %.c include/*.h
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f src/*.o $(BIN_DIR)/gestionnaire_jeu $(BIN_DIR)/joueur_robot $(BIN_DIR)/joueur_humain

.PHONY: all clean
