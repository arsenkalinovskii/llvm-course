all: frontend.out app.s

LINK_FLAGS = -lSDL2 -lm
STACK_FLAGS = -Wl,-z,stack-size=0x20000000
CXX = clang++
CC = clang
CXX_FLAGS = -std=c++23 -g
LLVM_FLAGS = $$(llvm-config --cppflags --ldflags --libs)
ANTLR_FLAGS = -I/usr/include/antlr4-runtime/ -lantlr4-runtime

app.s: frontend.out
	./$< app.mylang $@

frontend.out: visitor.cpp main.cpp ../App/sim.c myLangLib.a
	$(CXX) $^ $(CXX_FLAGS) $(ANTLR_FLAGS) $(LLVM_FLAGS) $(LINK_FLAGS) $(STACK_FLAGS) -o $@

VISITOR_DIR = Visitor

SRC = $(wildcard $(VISITOR_DIR)/*.cpp)
OBJ = $(patsubst $(VISITOR_DIR)/%.cpp, $(VISITOR_DIR)/build/%.o, $(SRC))

myLangLib.a: $(OBJ)
	ar cr $@ $(OBJ)

$(VISITOR_DIR)/build/%.o: $(VISITOR_DIR)/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXX_FLAGS) -c $(ANTLR_FLAGS) $< -o $@

clean:
	-rm -rf Visitor
	-rm -rf .antlr
	-rm frontend.out
	-rm app.s

.PHONY: all clean