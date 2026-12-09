# Smart Library Room Access - build
#
#   make            -> program for the PC (to test the database/server parts)
#   make pi         -> program for the Raspberry Pi 4 (Buildroot cross-compiler)
#   make test       -> test programs for the PC (DatabaseTest, ReservationTest, AccessTest)
#   make clean
#
# For "make pi" the Buildroot cross-compiler must be in the PATH:
#   export PATH=$PATH:~/buildroot/buildroot-2026.08/output/host/bin

TARGET   = smartlibrary

CC      ?= gcc
CXX     ?= g++
CFLAGS   = -O2 -Ithird_party/mongoose
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Isrc -Ithird_party/mongoose
LDLIBS   = -lsqlite3 -lpthread -lrt

# every .cpp inside src/ and its sub-folders, plus mongoose.c
SRC      = $(wildcard src/*.cpp src/*/*.cpp)
OBJ      = $(SRC:.cpp=.o) third_party/mongoose/mongoose.o

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

pi:
	$(MAKE) clean
	$(MAKE) CC=aarch64-linux-gcc CXX=aarch64-linux-g++

DB_SRC   = src/database/DatabaseEngine.cpp
RES_SRC  = src/reservation/ReservationManager.cpp
ACC_SRC  = $(wildcard src/access/*.cpp) $(wildcard src/device/*.cpp)

test:
	$(CXX) $(CXXFLAGS) tests/DatabaseTest.cpp $(DB_SRC) -o test_database $(LDLIBS)
	$(CXX) $(CXXFLAGS) tests/ReservationTest.cpp $(RES_SRC) $(DB_SRC) -o test_reservation $(LDLIBS)
	$(CXX) $(CXXFLAGS) tests/AccessTest.cpp $(ACC_SRC) $(DB_SRC) -o test_access $(LDLIBS)

clean:
	rm -f $(OBJ) $(TARGET) test_database test_reservation test_access fake_led fake_lock

.PHONY: all pi test clean
