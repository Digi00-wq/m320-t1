CXX      := clang++
CXXFLAGS := -std=c++23 -Wall -Wextra -O0
LDFLAGS  := 
LDLIBS   := $(shell pkg-config --libs absl_status absl_statusor absl_flat_hash_map absl_node_hash_map absl_node_hash_set)

TARGET   := docsearch.out

SRCS     := $(wildcard *.cpp)
OBJS     := $(SRCS:.cpp=.obj)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.obj: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean run
