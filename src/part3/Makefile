# Compiler
CXX = g++

# Compiler Flags
CXXFLAGS = -std=c++11 #-Wall

# Source files
SRCS = main.cpp filesystemoperator.cpp

# Output binary
OUT = fileSystemOper

# Rule to build the executable
$(OUT): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(OUT)

# Rule to run the executable with arguments
run1: $(OUT)
	./$(OUT) /home/sefa/Desktop/HW2_OS/part2/mySystem.dat dir /

run2: $(OUT)
	./$(OUT) /home/sefa/Desktop/HW2_OS/part2/mySystem.dat dumpe2fs
	
run3: $(OUT)
	./$(OUT) /home/sefa/Desktop/HW2_OS/part2/mySystem.dat read /subDirC/cf1.txt copyFile.txt

# Clean the generated files
clean:
	rm -f $(OUT)
