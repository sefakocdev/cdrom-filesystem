# CD-ROM Filesystem Simulator

## Description

This project simulates a simplified, read-only CD-ROM file system inspired by Section 4.5.3 of *Modern Operating Systems* by Andrew S. Tanenbaum. It implements an ISO 9660-like filesystem with contiguous disk allocation, recursive directory structures, and metadata-rich file and directory entries. The system is designed for educational purposes and fulfills all requirements of the related homework assignment.

## Features

- **Superblock**: Stores block size, root directory position, and block metadata.
- **Contiguous Disk Allocation**: Efficient block management for files and directories.
- **Recursive Directory Structure**: Supports nested directories and parent links.
- **File/Directory Entries**: Includes size, timestamp, and parent references.
- **Read-Only Operations**: Simulates CD-ROM behavior with write-once semantics.
- **In-Memory Buffering**: Minimizes disk writes and simulates write-once CD-ROM.
- **ISO 9660-like Format**: Compatible structure for learning and experimentation.

## Components

| Component         | Description                                                                 |
|-------------------|-----------------------------------------------------------------------------|
| `makeFileSystem`  | Creates the initial file system image (`.dat`) from a Linux directory.       |
|                   | - Implements `CDROMFileSystem` class                                        |
|                   | - Methods: `writeDirectory()`, `writeFile()`                                |
|                   | - Uses in-memory buffering before writing to disk                            |
| `fileSystemOper`  | Performs read-only operations on the `.dat` file system image.              |
|                   | - Implements `FileSystemOperator` class                                     |
|                   | - Methods: `readDirectoryEntries()`, `extractFileContent()`, etc.           |
|                   | - Supports commands: `dir`, `dumpe2fs`, `read`                              |

## Usage

### Create Filesystem Image
```sh
makeFileSystem 4 mySystem.dat /sefa/start
```
- `4`: Block size in KB (e.g., 4KB)
- `mySystem.dat`: Output file system image
- `/sefa/start`: Source Linux directory

### List Directory Contents
```sh
fileSystemOper mySystem.dat dir "/"
```

### Display Superblock and Block Info
```sh
fileSystemOper mySystem.dat dumpe2fs
```

### Read File from Virtual Filesystem
```sh
fileSystemOper mySystem.dat read "/usr/file2" linuxFile2.data
```
