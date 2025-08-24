# Compiler
CXX = g++

# Compiler Flags
CXXFLAGS = -std=c++11 #-Wall

# Source files
SRCS = main.cpp cdromfilesystem.cpp

# Output binary
OUT = makeFileSystem

# Rule to build the executable
$(OUT): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(OUT)

# Rule to run the executable with arguments
run: $(OUT)
	./$(OUT) 4 mySystem.dat /home/sefa/Desktop/ff

# Clean the generated files
clean:
	rm -f $(OUT)
