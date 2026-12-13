CXX ?= c++
CPPFLAGS += -Isrc -Isrc/third_party/glad/include -Isrc/third_party/stb
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Wpedantic -MMD -MP
LDLIBS += -lglfw -lopenal -lsndfile -ldl

sources := src/main.cpp $(wildcard src/game/*.cpp src/engine/*/*.cpp) src/third_party/glad/src/glad.cpp
objects := $(patsubst src/%.cpp,build/%.o,$(sources))

pit: $(objects)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

.PHONY: run clean
run: pit
	./pit

clean:
	rm -rf build pit

-include $(objects:.o=.d)
