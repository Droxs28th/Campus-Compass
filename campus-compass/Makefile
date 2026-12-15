# Build targets:
#   make            build the server and the command-line tool
#   make test       build and run the unit tests (needs GoogleTest)
#   make run        start the web server on http://localhost:8080
#   make clean      remove build output

CXX      ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CPPFLAGS += -Isrc -Ithird_party
LDLIBS   += -pthread

# Homebrew installs GoogleTest outside the default search path on macOS.
ifeq ($(shell uname), Darwin)
  GTEST_PREFIX := $(shell brew --prefix googletest 2>/dev/null)
  ifneq ($(GTEST_PREFIX),)
    TEST_CPPFLAGS += -I$(GTEST_PREFIX)/include
    TEST_LDFLAGS  += -L$(GTEST_PREFIX)/lib
  endif
endif

BUILD   := build
LIB_SRC := src/geo.cpp src/campus.cpp
LIB_OBJ := $(LIB_SRC:src/%.cpp=$(BUILD)/%.o)
TESTS   := $(wildcard tests/*.cpp)
TEST_OBJ := $(TESTS:tests/%.cpp=$(BUILD)/tests/%.o)

all: campus_server campus_cli

campus_server: $(LIB_OBJ) $(BUILD)/server.o
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

campus_cli: $(LIB_OBJ) $(BUILD)/cli.o
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

campus_tests: $(LIB_OBJ) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $(TEST_LDFLAGS) $^ -o $@ -lgtest -lgtest_main $(LDLIBS)

$(BUILD)/%.o: src/%.cpp src/*.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/tests/%.o: tests/%.cpp src/*.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(TEST_CPPFLAGS) $(CXXFLAGS) -c $< -o $@

test: campus_tests
	./campus_tests

run: campus_server
	./campus_server

clean:
	rm -rf $(BUILD) campus_server campus_cli campus_tests

.PHONY: all test run clean
