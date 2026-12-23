# make -> PC build | make pi -> Raspberry Pi (Buildroot aarch64-linux-g++ in PATH)
# make test -> test programs | make hwtest -> board test for the Pi | make clean

CC       = gcc
CXX      = g++
CFLAGS   = -O2 -Ithird_party/mongoose
# -Wno-unused-result: the drivers are written with write() without checking the result
CXXFLAGS = -std=c++17 -Wall -Wextra -Wno-unused-result -O2 -Isrc -Ithird_party/mongoose
# cross-compiler of Buildroot
PICXX    = aarch64-linux-g++
LDLIBS   = -lsqlite3 -lpthread -lrt

# all .cpp files of the program + the mongoose HTTP library
SRC = $(wildcard src/*.cpp src/*/*.cpp)
OBJ = $(SRC:.cpp=.o) third_party/mongoose/mongoose.o
# the database is used by every test
DB  = src/database/DatabaseEngine.cpp

# link the main program
smartlibrary: $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

# compile C++ and C files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# cross-compile for the Raspberry Pi
pi: clean
	$(MAKE) CC=aarch64-linux-gcc CXX=aarch64-linux-g++

# one test program per module
test:
	$(CXX) $(CXXFLAGS) tests/DatabaseTest.cpp $(DB) -o test_database $(LDLIBS)
	$(CXX) $(CXXFLAGS) tests/ReservationTest.cpp src/reservation/*.cpp $(DB) -o test_reservation $(LDLIBS)
	$(CXX) $(CXXFLAGS) tests/AccessTest.cpp src/access/*.cpp src/device/*.cpp $(DB) -o test_access $(LDLIBS)

# board test (LED, lock and card reader), always compiled for the Raspberry Pi
hwtest:
	$(PICXX) $(CXXFLAGS) tests/HardwareTest.cpp src/device/*.cpp -o test_hardware -lpthread

# remove everything that was built
clean:
	rm -f $(OBJ) smartlibrary test_database test_reservation test_access test_hardware fake_led fake_lock

.PHONY: pi test hwtest clean
