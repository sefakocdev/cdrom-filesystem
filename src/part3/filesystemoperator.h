#ifndef FILESYSTEMOPERATOR_H
#define FILESYSTEMOPERATOR_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <map>

const uint32_t MAX_FILE_SYSTEM_SIZE_KB = 1280;

struct Superblock {
    uint32_t blockSizeKB;               // Block size in KB
    uint32_t rootDirectoryLocation;     // Block where the root directory starts
    uint32_t totalBlocks;               // Total number of blocks
    uint32_t freeBlocks;                // Number of free blocks
};

struct DirectoryEntry {
    char parentDirIdentifier[8];        // Name of the parent directory
    char fileIdentifier[10];            // Name of the file
    char fileExtension[3];              // If it's a file, gives the extension; otherwise ""
    uint32_t fileLocation;              // Starting block of the file content. Location of dirEntry block for dirs.
    uint32_t fileSize;                  // Size of the file in bytes if it's a file; otherwise 0
    uint8_t dateTime[7];                // Date and time (year, month, day, hour, minute, second, timezone(UTC))
    uint8_t flags;                      // Flags to determine type (0=system, 1=directory, 2=file, 3=hidden)
};

class FileSystemOperator
{
public:
    FileSystemOperator(const std::string &fsDataFilePath);

    ~FileSystemOperator();

    void dumpe2fs();
    void dir(const std::string &path);
    void read(const std::string& path, const std::string& linuxFileName);

private:
    std::ifstream mFileStream;
    Superblock mSuperblock;
    std::vector<DirectoryEntry> mDirectoryEntries;
    uint32_t mFileCount; 
    uint32_t mDirCount; 

    void readSuperblock();
    void readDirectoryEntries(uint32_t blockNumber, std::vector<DirectoryEntry> &entries);
    void printDirectoryContents(const std::string &path, uint32_t blockNumber);
    
    void printDirEntry(DirectoryEntry entry);
    void extractFileContent(uint32_t blockNumber, uint32_t fileSize, const std::string& linuxFileName);


};

#endif