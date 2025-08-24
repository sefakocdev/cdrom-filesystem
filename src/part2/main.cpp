#include "cdromfilesystem.h"

int main(int argc, char* argv[])
{
	if (argc != 4 ){
        std::cerr << "Error: Invalid usage!\nValid usage example: ./makeFileSystem 4 mySystem.dat /ysa/start\n";
        return EXIT_FAILURE;
    }

     // Validate blockSizeKB
    int blockSizeKB;
    try {
        blockSizeKB = std::stoi(argv[1]);
    } catch (const std::invalid_argument& e) {
        std::cerr << "Error: Block size must be an integer!\n";
        return EXIT_FAILURE;
    } catch (const std::out_of_range& e) {
        std::cerr << "Error: Block size value out of range!\n";
        return EXIT_FAILURE;
    }

    // Check whether blockSizeKB is valid
    const uint32_t MAX_BLOCK_SIZE = MAX_FILE_SYSTEM_SIZE_KB / 2; // Based on minimum 2 blocks. (SuperBlock + RootDirEnt)
    if (blockSizeKB < 1 || blockSizeKB > MAX_BLOCK_SIZE) {
        std::cerr << "Error: Block size must be greater than 1 and less than or equal to " << MAX_BLOCK_SIZE << " KB.\n";
        return EXIT_FAILURE;
    }

    char *fsDataFile = argv[2];
    char *rootDir = argv[3];

    CDROMFileSystem cdfs(static_cast<uint32_t>(blockSizeKB), fsDataFile, rootDir);

    return EXIT_SUCCESS;
}
