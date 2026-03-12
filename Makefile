CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS =

BUILD_TYPE ?= release

AR = ar
ARFLAGS = cvr#uU

SRC_DIR = src
TEST_DIR = test
INCLUDE_DIR = include
BUILD_DIR = build
BIN_DIR = $(BUILD_DIR)/bin
BUILD_TEST_DIR = $(BUILD_DIR)/test

TEST_DBG_TARGET = $(BUILD_TEST_DIR)/yaml_like_parser_test_dbg
LIB_STATIC_TARGET = $(BIN_DIR)/libyaml_like_parser.a
LIB_SHARED_TARGET = $(BIN_DIR)/libyaml_like_parser.so



INCLUDES = -I$(INCLUDE_DIR) \
           -I$(SRC_DIR)




ifeq ($(BUILD_TYPE), test)
CFLAGS += -pedantic -Wfloat-equal -Wundef -Wcast-align -Wstrict-prototypes -Wwrite-strings -g -O0 -DDEBUG -MMD -MP
endif


SOURCES := $(shell find $(SRC_DIR) -name '*.c')
OBJECTS := $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SOURCES))


TEST_SOURCES := $(shell find $(TEST_DIR) -name '*.c')
TEST_OBJECTS := $(patsubst $(TEST_DIR)/%.c, $(BUILD_DIR)/%.o, $(TEST_SOURCES))



SRC_DEPS := $(OBJECTS:.o=.d)
TST_DEPS := $(TEST_OBJECTS:.o=.d)

all: lib test

lib: lib-static lib-shared
lib-static: $(LIB_STATIC_TARGET)
lib-shared: $(LIB_SHARED_TARGET)

test:
	@make $(TEST_DBG_TARGET) BUILD_TYPE=test
	@cp -r $(TEST_DIR)/* $(BUILD_TEST_DIR)/

#create dummy files to avoid errors when doing 'rm'
	@touch $(BUILD_TEST_DIR)/dummy.c $(BUILD_TEST_DIR)/dummy.h
	@rm $(BUILD_TEST_DIR)/*.c $(BUILD_TEST_DIR)/*.h



$(TEST_DBG_TARGET): $(OBJECTS) $(TEST_OBJECTS)
	@mkdir -p $(BUILD_TEST_DIR)
	$(CC) $(OBJECTS) $(TEST_OBJECTS) $(LDFLAGS) -o $(TEST_DBG_TARGET)
	@echo "Build target test/debug: $@"

$(LIB_STATIC_TARGET): $(OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(AR) $(ARFLAGS) $(LIB_STATIC_TARGET) $(OBJECTS)
	@echo "Build static archive library: $@"

$(LIB_SHARED_TARGET): $(OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -shared -fPIC -o $(LIB_SHARED_TARGET) $(SOURCES)
	@echo "Build shared object library: $@"


$(OBJECTS): $(SOURCES)
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(TEST_OBJECTS): $(TEST_SOURCES)
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@


clean:
	@rm -rf $(BUILD_DIR)
	@echo "Cleaned build directory"


.PHONY: clean all lib lib-static lib-shared test
-include $(SRC_DEPS)
-include $(TST_DEPS)
