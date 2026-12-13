CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

LDFLAGS = -pthread -lssl -lcrypto -lpqxx -lpq -lcpr -lcurl

TARGET = server
SRCS = main.cpp scripts/databaseManager.cpp scripts/workTMDB.cpp

OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean
