# Compiler and flags
CXX = g++
CXXFLAGS = -g -Wall -Werror
LDLIBS = -lncurses

# Sources and objects
SRCS = assignment1.cpp canvas.cpp queue.cpp terrain_map.cpp trainers.cpp world_map.cpp csv.cpp pokemon.cpp heap.c
OBJS = $(SRCS:.cpp=.o)
OBJS := $(OBJS:.c=.o)

# Target
assignment1: $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDLIBS)

# Pattern rules
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

%.o: %.c
	$(CXX) $(CXXFLAGS) -c $<

# Cleanup
clean:
	rm -f assignment1 *.o *~ core