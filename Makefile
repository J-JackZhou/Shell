# ==== Config ====
APP      := shell
SRC      := shell.c helpers.c
OBJ      := $(SRC:.c=.o)

CC       := cc
CFLAGS   := -Wall -Wextra -std=c11 -g -MMD -MP
LDFLAGS  :=

# ==== Default target ====
.PHONY: all
all: $(APP)

# Link step
$(APP): $(OBJ)
	$(CC) $(OBJ) -o $(APP) $(LDFLAGS)

# Compile step
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)

# ==== Convenience targets ====
.PHONY: run
run: $(APP)
	./$(APP)

.PHONY: clean
clean:
	rm -f $(APP) $(OBJ) $(OBJ:.o=.d)
