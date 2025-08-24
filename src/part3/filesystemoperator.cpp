#include "filesystemoperator.h"

FileSystemOperator::FileSystemOperator(const std::string &fsDataFilePath)
{
    mFileCount = 0;
    mDirCount = 0;

    mFileStream.open(fsDataFilePath, std::ios::in | std::ios::binary);
    if (!mFileStream.is_open()) {
        std::cerr << "Error: Unable to open file system data file!" << std::endl;
        exit(EXIT_FAILURE);
    }

    readSuperblock();

    readDirectoryEntries(mSuperblock.rootDirectoryLocation, mDirectoryEntries);

}

FileSystemOperator::~FileSystemOperator()
{
    if (mFileStream.is_open())
        mFileStream.close();
}

void FileSystemOperator::readSuperblock()
{
    mFileStream.seekg(0, std::ios::beg);
    mFileStream.read(reinterpret_cast<char*>(&mSuperblock), sizeof(Superblock));
    if (!mFileStream) {
        std::cerr << "Error: Failed to read superblock!" << std::endl;
        exit(EXIT_FAILURE);
    }
    
}

void FileSystemOperator::readDirectoryEntries(uint32_t blockNumber, std::vector<DirectoryEntry> &entries)
{
    if(blockNumber >= mSuperblock.totalBlocks) {
        return;
    }
    uint32_t nextDirEntryBlock = blockNumber + 1;
    // Calculate the starting position in the file based on the block number
    uint32_t blockOffset = blockNumber * mSuperblock.blockSizeKB * 1024;
    
    // Seek to the beginning of the block in the file
    mFileStream.seekg(blockOffset, std::ios::beg);


    // Loop through the block to read DirectoryEntry structures
    while (true) {
        DirectoryEntry entry;
        
        // Read a DirectoryEntry from the file
        mFileStream.read(reinterpret_cast<char*>(&entry), sizeof(DirectoryEntry));
        
        // Check if the entry is valid (not empty)
        if (std::strlen(entry.fileIdentifier) == 0) {
            break; // Stop reading if the fileIdentifier is empty
        }

        if(entry.flags == 2) {
            mFileCount += 1;
            nextDirEntryBlock += (entry.fileSize + mSuperblock.blockSizeKB * 1024 - 1) / (mSuperblock.blockSizeKB * 1024);
        }
        else if(entry.flags == 1){
            mDirCount += 1;
        }
        entries.push_back(entry);

        // Move to the next DirectoryEntry in the block
        blockOffset += sizeof(DirectoryEntry);

        if(blockOffset >= ((blockNumber + 1) * mSuperblock.blockSizeKB * 1024)){
            if(nextDirEntryBlock >= mSuperblock.totalBlocks) {
                return;
            }
            blockOffset = nextDirEntryBlock * mSuperblock.blockSizeKB * 1024;
            nextDirEntryBlock += 1;
        }
    }
    readDirectoryEntries(nextDirEntryBlock, entries);
}

void FileSystemOperator::printDirectoryContents(const std::string &path, uint32_t blockNumber)
{
    std::vector<DirectoryEntry> entries;
    readDirectoryEntries(blockNumber, entries);

    for (const auto &entry : entries) {
        std::cout << entry.fileIdentifier;
        if (entry.flags == 1) { // Directory
            std::cout << "/";
        } else if (entry.flags == 2) { // File
            std::cout << "." << entry.fileExtension;
        }
        std::cout << " (" << entry.fileSize << " bytes)" << std::endl;
    }
}

void FileSystemOperator::printDirEntry(DirectoryEntry entry)
{
    std::cout << "Parent Directory Identifier: " << entry.parentDirIdentifier << std::endl;
    std::cout << "File Identifier: " << entry.fileIdentifier << std::endl;
    std::cout << "File Extension: " << entry.fileExtension << std::endl;
    std::cout << "File Location: " << entry.fileLocation << std::endl;
    std::cout << "File Size: " << entry.fileSize << " bytes" << std::endl;
    std::cout << "Date and Time: ";
    std::cout << static_cast<int>(entry.dateTime[0]) << "-" 
              << static_cast<int>(entry.dateTime[1]) << "-" 
              << static_cast<int>(entry.dateTime[2]) << " " 
              << static_cast<int>(entry.dateTime[3]) << ":" 
              << static_cast<int>(entry.dateTime[4]) << ":" 
              << static_cast<int>(entry.dateTime[5]) << std::endl;
    std::cout << "Flags: " << static_cast<int>(entry.flags) << std::endl;
    std::cout << std::endl; // Newline for better readability
    std::cout.flush();
}

void FileSystemOperator::extractFileContent(uint32_t blockNumber, uint32_t fileSize, const std::string& linuxFileName)
{
    // Calculate the starting position in the file based on the block number
    uint32_t blockOffset = blockNumber * mSuperblock.blockSizeKB * 1024;

    // Seek to the beginning of the block in the file
    mFileStream.seekg(blockOffset, std::ios::beg);

    // Check if the file stream is ready
    if (!mFileStream) {
        std::cerr << "Error: Unable to seek to the specified block!" << std::endl;
        return;
    }

    // Read the file content into a buffer
    std::vector<char> buffer(fileSize);
    mFileStream.read(buffer.data(), fileSize);

    // Check if reading was successful
    if (!mFileStream) {
        std::cerr << "Error: Failed to read file content!" << std::endl;
        return;
    }

    // Open an output file stream to create and write to linuxFileName
    std::ofstream outputFile(linuxFileName, std::ios::out | std::ios::binary);
    if (!outputFile.is_open()) {
        std::cerr << "Error: Unable to create " << linuxFileName << std::endl;
        return;
    }

    // Write the buffer content to the new file
    outputFile.write(buffer.data(), fileSize);

    // Check if writing was successful
    if (!outputFile) {
        std::cerr << "Error: Failed to write file content to " << linuxFileName << std::endl;
        return;
    }

    // Close the output file
    outputFile.close();
}

void FileSystemOperator::dumpe2fs() {
    // Print basic filesystem information
    std::cout << "\nTotal Block Count: " << mSuperblock.totalBlocks << std::endl;
    std::cout << "Free Block Count: " << mSuperblock.freeBlocks << std::endl;
    std::cout << "Block Size: " << mSuperblock.blockSizeKB << " KB" << std::endl;
    std::cout << "Number of Files: " << mFileCount << std::endl;
    std::cout << "Number of Directories: " << mDirCount << std::endl << std::endl;

    // Create a map to keep track of which blocks are occupied and by which files
    std::map<uint32_t, std::pair<std::string, float>> blockMap;

    // Iterate through all directory entries to collect information
    for (const auto& entry : mDirectoryEntries) {
        if (entry.flags == 1) { // Directory
            blockMap[entry.fileLocation] = std::make_pair("Directory Entries Block", 100.0f);
        } else if (entry.flags == 2) { // File
            uint32_t blocksNeeded = (entry.fileSize + mSuperblock.blockSizeKB * 1024 - 1) / (mSuperblock.blockSizeKB * 1024);
            for (uint32_t i = 0; i < blocksNeeded; i++) {
                uint32_t blockNumber = entry.fileLocation + i;
                float usagePercent = 100.0f;
                
                if (i == blocksNeeded - 1) { // Last block
                    uint32_t lastBlockSize = entry.fileSize % (mSuperblock.blockSizeKB * 1024);
                    if (lastBlockSize != 0) {
                        usagePercent = (static_cast<float>(lastBlockSize) / (mSuperblock.blockSizeKB * 1024)) * 100.0f;
                    }
                }

                blockMap[blockNumber] = std::make_pair(std::string(entry.fileIdentifier) + "." + std::string(entry.fileExtension), usagePercent);
            }
        }
    }

    // List all blocks and indicate if they are occupied or free
    std::cout << "Occupied and Free Blocks:" << std::endl;
    for (uint32_t blockNum = 0; blockNum < mSuperblock.totalBlocks; ++blockNum) {
        if (blockMap.find(blockNum) != blockMap.end()) {
            const auto& blockInfo = blockMap[blockNum];
            std::cout << "Block " << blockNum << ": " << blockInfo.first 
                      << "\t (Usage: " << blockInfo.second << "%)" << std::endl;
        } else {
            std::cout << "Block " << blockNum << ": Free Block" << std::endl;
        }
    }

    std::cout.flush(); // Ensure all output is flushed to the console
}


void FileSystemOperator::dir(const std::string& path)
{
    std::cout << "Listing directory contents for: " << path << std::endl << std::endl;

    std::string currentPath = path;

    // Remove leading '/'
    currentPath = currentPath.substr(1);

    // Find the first '/'
    size_t pos = currentPath.find('/');

    // Extract parentName and determine if there is a childName
    std::string parentName = "";
    std::string childName;
    size_t nextPos;

    bool isParentFound = false;

    uint32_t totalFiles = 0;
    uint32_t totalDirs = 0;

    for (const auto& entry : mDirectoryEntries) {
        if (parentName == "") {
            parentName = entry.fileIdentifier;
            childName = pos != std::string::npos ? currentPath.substr(0, pos) : currentPath;
        }
        else if (childName.empty() && entry.parentDirIdentifier == parentName) {
            isParentFound = true;
            if (entry.flags == 1) { // Directory
                std::cout << "<DIR> \t" << entry.fileIdentifier << " \t" 
                          << static_cast<int>(entry.dateTime[0]) << "-"
                          << static_cast<int>(entry.dateTime[1]) << "-"
                          << static_cast<int>(entry.dateTime[2]) << " "
                          << static_cast<int>(entry.dateTime[3]) << ":"
                          << static_cast<int>(entry.dateTime[4]) << ":"
                          << static_cast<int>(entry.dateTime[5]) << std::endl;
                totalDirs++;
            } else if (entry.flags == 2) { // File
                std::cout << "<FILE> \t" << entry.fileIdentifier << "." << entry.fileExtension << "\t\t"
                          << static_cast<int>(entry.dateTime[0]) << "-"
                          << static_cast<int>(entry.dateTime[1]) << "-"
                          << static_cast<int>(entry.dateTime[2]) << " "
                          << static_cast<int>(entry.dateTime[3]) << ":"
                          << static_cast<int>(entry.dateTime[4]) << ":"
                          << static_cast<int>(entry.dateTime[5]) << std::endl;
                totalFiles++;
            }
        }
        else if (entry.parentDirIdentifier == parentName && entry.fileIdentifier == childName) {
            parentName = pos != std::string::npos ? currentPath.substr(0, pos) : currentPath;
            childName = (nextPos != std::string::npos) ? currentPath.substr(pos + 1, nextPos - (pos + 1)) : currentPath.substr(pos + 1);
            // Remove parentName from path if there's a childName
            if (!childName.empty()) {
                currentPath = currentPath.substr(pos);
            } else {
                currentPath = "/";
            }
        }
    }

    if (!isParentFound) {
        std::cerr << "Error: No entry can be found!" << std::endl;
    }

    // Print the total number of files and directories
    std::cout << "\nTotal Files: " << totalFiles << std::endl;
    std::cout << "Total Directories: " << totalDirs << std::endl;
}



void FileSystemOperator::read(const std::string& path, const std::string& linuxFileName)
{
    std::cout << "Listing directory contents for: " << path << std::endl << std::endl;

    std::string currentPath = path;

    // Remove leading '/'
    currentPath = currentPath.substr(1);

    // Find the first '/'
    size_t pos = currentPath.find('/');

    // Extract parentName and determine if there is a childName
    std::string parentName = "";
    std::string childName;
    size_t nextPos;

    bool isParentFound = false;
    
    std::string curFileName;
    DirectoryEntry dirEntry;

    for (const auto& entry : mDirectoryEntries) {
        curFileName = std::string(entry.fileIdentifier) + "." + std::string(entry.fileExtension);
        if (parentName == "") {
            parentName = entry.fileIdentifier;
            childName = pos != std::string::npos ? currentPath.substr(0, pos) : currentPath;
        }
        else if (entry.flags == 2 && entry.parentDirIdentifier == parentName && curFileName == childName) {
            isParentFound = true;
            dirEntry = entry;
        }
        else if (entry.flags == 2 && entry.parentDirIdentifier == parentName &&  curFileName == childName && entry.fileIdentifier == childName) {
            parentName = pos != std::string::npos ? currentPath.substr(0, pos) : currentPath;
            childName = (nextPos != std::string::npos) ? currentPath.substr(pos + 1, nextPos - (pos + 1)) : currentPath.substr(pos + 1);
            // Remove parentName from path if there's a childName
            if (!childName.empty()) {
                currentPath = currentPath.substr(pos);
            } else {
                currentPath = "/";
            }
        }
        else if (entry.parentDirIdentifier == parentName &&  (curFileName == childName) || entry.fileIdentifier == childName) {
            parentName = pos != std::string::npos ? currentPath.substr(0, pos) : currentPath;
            childName = (nextPos != std::string::npos) ? currentPath.substr(pos + 1, nextPos - (pos + 1)) : currentPath.substr(pos + 1);
            // Remove parentName from path if there's a childName
            if (!childName.empty()) {
                currentPath = currentPath.substr(pos);
            } else {
                currentPath = "/";
            }
        }
    }

    if (!isParentFound) {
        std::cerr << "Error: No entry can be found!" << std::endl;
    }

    extractFileContent(dirEntry.fileLocation , dirEntry.fileSize, linuxFileName);

    std::cout << "File content successfully written to " << linuxFileName << std::endl;
}