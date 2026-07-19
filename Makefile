CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

SRCS = main.cpp lexer.cpp parser.cpp AST.cpp standardizer.cpp CSE.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = rpal20

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean