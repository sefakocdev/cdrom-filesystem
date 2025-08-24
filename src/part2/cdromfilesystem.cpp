#include "cdromfilesystem.h"

CDROMFileSystem::CDROMFileSystem(uint32_t pBlockSizeKB, char *pFSDataFile, char *pRootDir)
    : mCurDirEntryBlock(1), mCurDirEntryOffset(0), mNextFreeBlock(2), mBufferCurrentBlock(0)
{
    mSuperblock.blockSizeKB = pBlockSizeKB;
    mSuperblock.totalBlocks = static_cast<uint32_t>(MAX_FILE_SYSTEM_SIZE_KB / pBlockSizeKB);
    mSuperblock.rootDirectoryLocation = 1;

    mBuffer = new char[MAX_FILE_SYSTEM_SIZE_KB * 1024];
    std::memset(mBuffer, 0, MAX_FILE_SYSTEM_SIZE_KB * 1024); // Initialize buffer with zeros

    uint32_t rootBlockNumber = mSuperblock.rootDirectoryLocation;
    writeDirectory(pRootDir, rootBlockNumber, "");

    mSuperblock.freeBlocks = mSuperblock.totalBlocks - mNextFreeBlock;

    // Write the superblock with the correct number of free blocks
    writeSuperblock();

    mFileStream.open(pFSDataFile, std::ios::out | std::ios::binary);
    if (!mFileStream.is_open()) {
        std::cerr << "Error: Unable to open file system data file!" << std::endl;
        delete[] mBuffer;
        exit(EXIT_FAILURE);
    }

    // Write buffer to file
    mFileStream.write(mBuffer, MAX_FILE_SYSTEM_SIZE_KB * 1024);
    mFileStream.flush();
    if (!mFileStream) {
        std::cerr << "Error: Writing to file system data file failed!" << std::endl;
        delete[] mBuffer;
        mFileStream.close();
        exit(EXIT_FAILURE);
    }


    std::cout << "File sytem creation successful!" << std::endl;
}

CDROMFileSystem::~CDROMFileSystem()
{
    if (mFileStream.is_open())
        mFileStream.close();

    if (mBuffer)
        delete[] mBuffer;
}

void CDROMFileSystem::writeSuperblock()
{
    std::memcpy(mBuffer, &mSuperblock, sizeof(Superblock));
}

void CDROMFileSystem::writeDirectoryEntry(const DirectoryEntry &pEntry)
{
    if(mCurDirEntryBlock >= mSuperblock.totalBlocks) {
        std::cerr << "Error: insufficient space!" << std::endl;
        exit(EXIT_FAILURE);
    }
    if (mSuperblock.blockSizeKB * 1024 - mCurDirEntryOffset < sizeof(DirectoryEntry)) {
        mCurDirEntryBlock = mNextFreeBlock;
        mNextFreeBlock += 1;
        mCurDirEntryOffset = 0;
        
        if(mCurDirEntryBlock >= mSuperblock.totalBlocks) {
            std::cerr << "Error: insufficient space!" << std::endl;
            exit(EXIT_FAILURE);
        }
    }
    uint32_t blockOffset = mCurDirEntryBlock * mSuperblock.blockSizeKB * 1024 + mCurDirEntryOffset;
    std::memcpy(mBuffer + blockOffset, &pEntry, sizeof(DirectoryEntry));
    mCurDirEntryOffset += sizeof(DirectoryEntry);
}

bool CDROMFileSystem::isValidName(const char *name, bool isFile, char *identifier, char *extension)
{
    const char *dotPos = strrchr(name, '.');

    if (isFile) {
        // If file, split name and extension
        if (dotPos != nullptr && dotPos != name && strlen(dotPos) > 1) {
            strncpy(identifier, name, dotPos - name);
            identifier[dotPos - name] = '\0'; // Null-terminate identifier
            strncpy(extension, dotPos + 1, 3);
            extension[3] = '\0'; // Null-terminate extension
            if (strlen(identifier) > 8 || strlen(extension) != 3) {
                return false; // Invalid if name > 8 or extension != 3
            }
        } else {
            return false; // No valid extension
        }
    } else {
        // If directory, only name
        strncpy(identifier, name, 8);
        identifier[8] = '\0'; // Null-terminate identifier
        if (strlen(identifier) > 8) {
            return false; // Invalid if name > 8
        }
        extension[0] = '\0'; // No extension for directories
    }

    return true;
}

void CDROMFileSystem::writeDirectory(const char *pDirPath, uint32_t &pBlockNumber, const char *pParentDirIdentifier)
{
    struct stat pathStat;
    stat(pDirPath, &pathStat);

    DirectoryEntry dirEntry;
    char identifier[9] = {0}; // Extra byte for null terminator
    char extension[4] = {0};  // Extra byte for null terminator

    // Extract name from path
    const char *name = strrchr(pDirPath, '/') + 1;

    // Validate name and fill identifier and extension
    if (!isValidName(name, S_ISREG(pathStat.st_mode), identifier, extension)) {
        std::cerr << "Error: Invalid name format for entry: " << pDirPath << std::endl;
        return; // Skip invalid entries
    }
    strcpy(dirEntry.fileIdentifier, identifier);
    strcpy(dirEntry.parentDirIdentifier, pParentDirIdentifier);
    strcpy(dirEntry.fileExtension, extension);

        dirEntry.fileIdentifier[9] = '\0'; // Null-terminate identifier

    if (S_ISDIR(pathStat.st_mode)) {  // it is a directory
        dirEntry.flags = 1;
        dirEntry.fileSize = 0;
        dirEntry.fileExtension[0] = '\0'; // No extension for directories

        // Write Directory entry
        dirEntry.fileLocation = mCurDirEntryBlock;
        writeDirectoryEntry(dirEntry);

        DIR *dir = opendir(pDirPath);
        if (!dir) {
            std::cerr << "Error: Unable to open directory!" << std::endl;
            exit(EXIT_FAILURE);
        }

        // Collect all entries first
        std::vector<char*> entries;
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
                char *childPath = new char[strlen(pDirPath) + strlen(entry->d_name) + 2];
                sprintf(childPath, "%s/%s", pDirPath, entry->d_name);
                entries.push_back(childPath);
            }
        }

        closedir(dir);  // Close the directory before recursion

        // Process each entry after closing the directory
        for (char *childPath : entries) {
            uint32_t childBlockNumber = mNextFreeBlock;

            // process the subdirectory or file
            writeDirectory(childPath, childBlockNumber, dirEntry.fileIdentifier);
            delete[] childPath; // Free allocated memory for child path
        }
    } else if (S_ISREG(pathStat.st_mode)) {   // it is a file
        dirEntry.flags = 2; // File
        dirEntry.fileSize = pathStat.st_size;

        dirEntry.fileLocation = mNextFreeBlock;

        writeFile(pDirPath);

        writeDirectoryEntry(dirEntry);
    }

}

void CDROMFileSystem::writeFile(const char *pFilePath)
{
    if(mCurDirEntryBlock >= mSuperblock.totalBlocks) {
        std::cerr << "Error: insufficient space!" << std::endl;
        exit(EXIT_FAILURE);
    }

    struct stat fileStat;
    stat(pFilePath, &fileStat);

    std::ifstream fileStream(pFilePath, std::ios::in | std::ios::binary);
    if (!fileStream.is_open()) {
        std::cerr << "Error: Unable to open file " << pFilePath << std::endl;
        return;
    }

    // Read file data
    char *fileBuffer = new char[fileStat.st_size];
    fileStream.read(fileBuffer, fileStat.st_size);
    fileStream.close();
    
    // Write file data to buffer
    std::memcpy(mBuffer + mNextFreeBlock * mSuperblock.blockSizeKB * 1024, fileBuffer, fileStat.st_size);

    mNextFreeBlock += ( fileStat.st_size  / (mSuperblock.blockSizeKB * 1024) ) + 1;

    delete[] fileBuffer;
}