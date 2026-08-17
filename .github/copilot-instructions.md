# Copilot Instructions for `via`

This repository is in early development. This document will guide future Copilot sessions as the codebase grows.

## Repository Status

- **Project Type**: Vim-compatible text editor clone
- **Language(s)**: C (C90/C89 standard)
- **License**: Public Domain (CC0)
- **Development Stage**: Initial setup

## Build and Test Commands

C project built with clang toolchain and Makefile:

```bash
# Build with clang
make

# Build with debug symbols and clang
make DEBUG=1

# Run the editor
./via [filename]

# Test (when test suite exists)
make test

# Clean build artifacts
make clean

# Verbose build (see compiler flags)
make VERBOSE=1
```

**Toolchain**: Clang/LLVM (CC environment variable defaults to clang in Makefile)

## Architecture

A vim-like text editor implemented in C90. Key components will likely include:

- **Terminal I/O**: Raw terminal handling for key input and screen rendering
- **Buffer Management**: Text buffer data structures for document content
- **Command Parser**: Vi/Vim command interpretation and execution
- **Display Engine**: Screen drawing and cursor management
- **Mode System**: Insert, Normal, Command, and Visual modes
- **Undo/Redo Stack**: Change tracking and reversion

## Key Conventions

**C90 Compliance**:
- Declare variables at the start of blocks/functions
- No C99+ features (variable declarations mid-function, // comments sparingly)
- POSIX compliance preferred for portability

**Code Style**:
- [To be determined - document as patterns emerge]
- Function naming conventions
- Struct/type naming conventions
- Error handling patterns

**License Header**:
- All source files are public domain (CC0). Include license notice or reference in file headers as needed.

## Useful References

- **LICENSE**: [Check the LICENSE file for project permissions and attribution requirements]

---

**Note**: Update this file as the codebase develops to maintain its accuracy and usefulness for future Copilot sessions.
