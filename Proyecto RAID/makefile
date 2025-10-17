CXX = g++
CXXFLAGS = -Wall -g -O3

TARGET = raid.out

SRCS = raid.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)
	@./$(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

build: $(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

rebuild: clean all

.PHONY: all build clean rebuild