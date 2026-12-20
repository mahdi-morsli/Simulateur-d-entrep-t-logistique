CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Werror -O2 -Iinclude $(CFLAGS_EXTRA)
LDFLAGS =

# Linux : executable "classique" (non PIE) pour que l'explorateur de fichiers
# l'ouvre par un double-clic (un executable PIE y est vu comme une bibliotheque).
ifeq ($(shell uname -s 2>/dev/null),Linux)
LDFLAGS += -no-pie
endif

SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:.c=.o)
OBJ_LIB = $(filter-out src/main.o, $(OBJ))

TARGET  = entrepot
GEN     = generateur
TESTS   = tests/test_entrepot

.PHONY: all clean test scenarios

all: $(TARGET) $(GEN)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

src/%.o: src/%.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

# Generateur de scenarios : programme separe
$(GEN): outils/generateur.c src/lancement.c include/lancement.h
	$(CC) $(CFLAGS) outils/generateur.c src/lancement.c -o $@ $(LDFLAGS)

# Programme de test : listes, pile, file, liste double, lecture, verificateur
$(TESTS): tests/test_main.c $(OBJ_LIB)
	$(CC) $(CFLAGS) tests/test_main.c $(OBJ_LIB) -o $@ $(LDFLAGS)

test: $(TESTS)
	./$(TESTS)

# Regenere les scenarios de travail avec le generateur
scenarios: $(GEN)
	./$(GEN) scenarios/02_petit     20  9  4  30   60 2
	./$(GEN) scenarios/03_moyen     41 15 10 120  500 3
	./$(GEN) scenarios/04_grand     60 30 20 400 1000 4
	./$(GEN) scenarios/05_reference 50 20 15 150  500 5

clean:
	rm -f $(OBJ) $(TARGET) $(GEN) $(TESTS) $(TARGET).exe $(GEN).exe $(TESTS).exe simulation.log
