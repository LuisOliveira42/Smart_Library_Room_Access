# make -> PC build | make pi -> Raspberry Pi (Buildroot aarch64-linux-g++ in PATH)
# make test -> test programs | make clean

CC       = gcc
CXX      = g++
CFLAGS   = -O2 -Ithird_party/mongoose
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Isrc -Ithird_party/mongoose
LDLIBS   = -lsqlite3 -lpthread -lrt

SRC = $(wildcard src/*.cpp src/*/*.cpp)
OBJ = $(SRC:.cpp=.o) third_party/mongoose/mongoose.o
DB  = src/database/DatabaseEngine.cpp

smartlibrary: $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

pi: clean
	$(MAKE) CC=aarch64-linux-gcc CXX=aarch64-linux-g++

test:
	$(CXX) $(CXXFLAGS) tests/DatabaseTest.cpp $(DB) -o test_database $(LDLIBS)
	$(CXX) $(CXXFLAGS) tests/ReservationTest.cpp src/reservation/*.cpp $(DB) -o test_reservation $(LDLIBS)
	$(CXX) $(CXXFLAGS) tests/AccessTest.cpp src/access/*.cpp src/device/*.cpp $(DB) -o test_access $(LDLIBS)

clean:
	rm -f $(OBJ) smartlibrary test_database test_reservation test_access fake_led fake_lock

.PHONY: pi test clean
