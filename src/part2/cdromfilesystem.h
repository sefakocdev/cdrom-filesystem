#ifndef CDROMFILESYSTEM_H
#define CDROMFILESYSTEM_H

#include <iostream>
#include <fstream>
#include <vector>
#include <ctime>
#include <cstring>
#include <list>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>

const uint32_t MAX_FILE_SYSTEM_SIZE_KB = 1280;

struct Superblock {
    uint32_t blockSizeKB;               // Block size in KB
    uint32_t rootDirectoryLocation;     // Block where the root directory starts
    uint32_t totalBlocks;               // Total number of blocks
    uint32_t freeBlocks;                // Number of free blocks
};

struct DirectoryEntry {
    char parentDirIdentifier[8];        // Name of the parent directory
    char fileIdentifier[10];             // Name of the file
    char fileExtension[3];              // If it's a file, gives the extension; otherwise ""
    uint32_t fileLocation;              // Starting block of the file content. Location of dirEntry block for dirs.
    uint32_t fileSize;                  // Size of the file in bytes if it's a file; otherwise 0
    uint8_t dateTime[7];                // Date and time (year, month, day, hour, minute, second, timezone
    uint8_t flags;                      // Flags to determine type (0=system, 1=directory, 2=file, 3=hidden)
};

// Filesystem Class Definition
class CDROMFileSystem {
public:
    CDROMFileSystem(uint32_t pBlockSizeKB, char *pFSDataFile, char *pRootDir);

    ~CDROMFileSystem();

private:
    std::ofstream mFileStream;
    Superblock mSuperblock;
    char *mBuffer;              // Buffer for writing data in once
    uint32_t mCurDirEntryBlock; // Current block for directory entries
    uint32_t mCurDirEntryOffset; // Offset in the current directory entry block
    uint32_t mNextFreeBlock;    // Next free block for files
    uint32_t mBufferCurrentBlock; // Current offset in the buffer
    
    void writeSuperblock();

    void writeDirectory(const char *pDirPath, uint32_t &pBlockNumber, const char *pParentDirIdentifier);

    void writeFile(const char *pFilePath);

    void writeDirectoryEntry(const DirectoryEntry &pEntry);

    bool isValidName(const char *name, bool isFile, char *identifier, char *extension);
};

#endif