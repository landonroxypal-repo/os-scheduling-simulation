SRC_DIR := src
OBJ_DIR := obj
BIN_DIR := bin
TEST_DIR := tests

# Because windows sucks...
ifeq ($(OS),Windows_NT)
  EXT := .exe
endif
EXE := $(BIN_DIR)/project3$(EXT)

SRC := $(wildcard $(SRC_DIR)/*.c)

OBJ := $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

#Testing
TEST_SRC := $(wildcard $(TEST_DIR)/*.c)
TEST_OBJ := $(TEST_SRC:$(TEST_DIR)/%.c=$(OBJ_DIR)/%.o)
TEST_EXES := $(TEST_SRC:$(TEST_DIR)/%.c=$(BIN_DIR)/%$(EXT))
LIB_OBJ := $(filter-out $(OBJ_DIR)/main.o,$(OBJ))

CPPFLAGS := -Iinclude -MMD -MP #-MMD and -MP generate header dependencies automatically
CFLAGS := -Wall
LDLIBS := -lm

all: $(EXE)

.PHONY: all clean test run

#Note: CC is a built-in variaable already containing what is needed when compiling and linking in C
$(EXE): $(OBJ) | $(BIN_DIR)
	$(CC) $^ $(LDLIBS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN_DIR) $(OBJ_DIR):
	mkdir -p $@

# Same as above SRC reader, but now it reads from tests and compiles object files
$(OBJ_DIR)/%.o: $(TEST_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Static pattern rule that applies to files in test executables
$(TEST_EXES): $(BIN_DIR)/%$(EXT): $(OBJ_DIR)/%.o $(LIB_OBJ) | $(BIN_DIR)
	$(CC) $^ $(LDLIBS) -o $@

test: $(TEST_EXES)
	@for t in $^; do echo "== $$t"; ./$$t || exit 1; done

clean:
# Note: @ disables the echoing of the command
	@$(RM) -rv $(BIN_DIR) $(OBJ_DIR)

run: $(EXE) $(BIN_DIR)
	./$(EXE)

redirect: $(EXE) $(BIN_DIR)
	./$(EXE) > output.txt

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d)
# The dash silences errors when files don't exist (yet)