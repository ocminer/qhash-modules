CXX = g++
CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -I.

# Source files
SRCS = qhash.cpp \
       crypto/sha256.cpp

OBJS = $(SRCS:.cpp=.o)

# Test program
TEST_SRC = test_qhash.cpp
TEST_OBJ = $(TEST_SRC:.cpp=.o)
TEST_BIN = test_qhash

# Debug program
DEBUG_SRC = debug_qhash.cpp
DEBUG_OBJ = $(DEBUG_SRC:.cpp=.o)
DEBUG_BIN = debug_qhash

# Step debug program
STEP_DEBUG_SRC = step_debug.cpp
STEP_DEBUG_OBJ = $(STEP_DEBUG_SRC:.cpp=.o)
STEP_DEBUG_BIN = step_debug

# Library
LIB = libqhash.a

all: $(LIB) $(TEST_BIN) $(DEBUG_BIN) $(STEP_DEBUG_BIN)

$(LIB): $(OBJS)
	ar rcs $@ $^

$(TEST_BIN): $(TEST_OBJ) $(LIB)
	$(CXX) $(CXXFLAGS) -o $@ $< -L. -lqhash

$(DEBUG_BIN): $(DEBUG_OBJ) $(LIB)
	$(CXX) $(CXXFLAGS) -o $@ $< -L. -lqhash

$(STEP_DEBUG_BIN): $(STEP_DEBUG_OBJ) $(LIB)
	$(CXX) $(CXXFLAGS) -o $@ $< -L. -lqhash

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TEST_OBJ) $(LIB) $(TEST_BIN)

.PHONY: all clean
