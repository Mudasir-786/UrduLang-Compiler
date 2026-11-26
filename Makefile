CC = gcc
FLEX = flex
BISON = bison
CFLAGS = -Wall -Wextra -DUSE_BISON -Isrc -Ibuild

BUILD_DIR = build
SRC_DIR = src

SRCS = $(SRC_DIR)/ast.c \
       $(SRC_DIR)/symtab.c \
       $(SRC_DIR)/semantic.c \
       $(SRC_DIR)/ir.c \
       $(SRC_DIR)/interp.c \
       $(SRC_DIR)/json_export.c \
       $(SRC_DIR)/main.c

TARGET = $(BUILD_DIR)/urdulang

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/parser.tab.c $(BUILD_DIR)/parser.tab.h: $(SRC_DIR)/parser.y | $(BUILD_DIR)
	$(BISON) -d -o $(BUILD_DIR)/parser.tab.c $(SRC_DIR)/parser.y

$(BUILD_DIR)/lex.yy.c: $(SRC_DIR)/lexer.l $(BUILD_DIR)/parser.tab.h | $(BUILD_DIR)
	$(FLEX) -o $(BUILD_DIR)/lex.yy.c $(SRC_DIR)/lexer.l

$(TARGET): $(BUILD_DIR)/parser.tab.c $(BUILD_DIR)/lex.yy.c $(SRCS)
	$(CC) $(CFLAGS) $(BUILD_DIR)/parser.tab.c $(BUILD_DIR)/lex.yy.c $(SRCS) -o $(TARGET)

test: $(TARGET)
	@bash run_tests.sh

clean:
	rm -rf $(BUILD_DIR) output.json

.PHONY: all test clean
