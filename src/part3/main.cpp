#include "filesystemoperator.h"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Error: Invalid usage!" << std::endl;
        std::cerr << "Usage: ./fileSystemOper PathOfmySystem.dat operation parameters" << std::endl;
        return EXIT_FAILURE;
    }

    std::string fsDataFilePath = argv[1];
    std::string operation = argv[2];

    FileSystemOperator fsOperator(fsDataFilePath);

    if (operation == "dir") {
        if (argc != 4) {
            std::cerr << "Error: Invalid usage for dir operation!" << std::endl;
            std::cerr << "Usage: ./fileSystemOper PathOfmySystem.dat dir /subDir/" << std::endl;
            return EXIT_FAILURE;
        }
        std::string path = argv[3];
        if ((path.front() == '/' && path.back() == '/') || (path.length() == 1 && path.front() == '/')) {
            fsOperator.dir(path);
        }
        else{
            std::cerr << "Error: Invalid directory path format!" << std::endl;
            std::cerr << "Path should start and end with '/' or be a single '/'" << std::endl;
            return EXIT_FAILURE;
        }
    } else if (operation == "dumpe2fs")  {
        if (argc != 3) {
            std::cerr << "Error: Invalid usage for dumpe2fs operation!" << std::endl;
            std::cerr << "Usage: ./fileSystemOper PathOfmySystem.dat dumpe2fs" << std::endl;
            return EXIT_FAILURE;
        }
        fsOperator.dumpe2fs();
    }
    else if (operation == "read")  {
        if (argc != 5) {
            std::cerr << "Error: Invalid usage for read operation!" << std::endl;
            std::cerr << "Usage: ./fileSystemOper PathOfmySystem.dat read /subDir/file linuxFile" << std::endl;
            return EXIT_FAILURE;
        }
        std::string path = argv[3];
        if (path.empty() || path.front() != '/' || path.back() == '/') {
            std::cerr << "Error: Invalid directory path format!" << std::endl;
            std::cerr << "Path should start with '/' and not finish with '/'" << std::endl;
            return EXIT_FAILURE;
        }
        fsOperator.read(path, argv[4]);
    }

    return EXIT_SUCCESS;
}
