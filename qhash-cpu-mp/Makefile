CXX = g++
CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -fopenmp -I.
LDFLAGS = -fopenmp

# Source files
SRCS = qhash.cpp \
       crypto/sha256.cpp

OBJS = $(SRCS:.cpp=.o)

# Test program
TEST_SRC = test_qhash.cpp
TEST_OBJ = $(TEST_SRC:.cpp=.o)
TEST_BIN = test_qhash

# Library
LIB = libqhash.a

all: $(LIB) $(TEST_BIN)

$(LIB): $(OBJS)
	ar rcs $@ $^

$(TEST_BIN): $(TEST_OBJ) $(LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $< -L. -lqhash

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TEST_OBJ) $(LIB) $(TEST_BIN)

.PHONY: all clean
