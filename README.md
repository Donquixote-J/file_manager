# CS3307 File Manager (Mac)

## Prerequisites

- **Environment**: Unix/Linux (e.g., Ubuntu, WSL, or Western's Gaul server).
- **Compiler**: G++ supporting **C++17**.
- **Library**: **wxWidgets** 3.0 or higher.



## How to Build

**A `Makefile` is provided to handle the compilation process.**

1. Open your terminal and navigate to the project directory.

2. Run the following command:

```bash
make
```

**This will use `wx-config` to link the necessary libraries and generate an executable named `file_manager`.**



## How to Run

**Once compiled, run the application by typing:**

```bash
./file_manager
```



## Features Implemented

- **File Listing**: Displays name, size, type, and modification date.
- **Navigation**: Double-click to open files or enter directories; manual path entry in the address bar.
- **File Management**: Supports New Folder, Rename, Delete (with confirmation), and Copy/Cut/Paste (with overwrite prompts).
- **Status Bar**: Displays feedback for operations like marking files for copy/cut.