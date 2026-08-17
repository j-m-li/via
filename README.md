# Via - A Vim Clone in C90

A minimal vim-compatible text editor written in ANSI C90 (C89) using the clang toolchain.

## Features

- **Vim-like editing**: Normal mode, Insert mode, and Command mode
- **Terminal UI**: Raw terminal I/O with proper screen rendering
- **Buffer management**: Open, edit, and save text files
- **C90 compliance**: Pure ANSI C90 for maximum portability

## Building

```bash
make              # Build with clang
make DEBUG=1      # Build with debug symbols
make VERBOSE=1    # See compiler flags
make clean        # Remove build artifacts
```

## Usage

```bash
./via [filename]  # Open file for editing (or create new)
```

## Editor Commands

### Normal Mode (default)

- `i` - Enter Insert mode
- `h/j/k/l` or arrow keys - Navigate cursor
- `g` - Jump to start of document
- `G` - Jump to end of document
- `:` - Enter Command mode

### Insert Mode

- `Esc` - Return to Normal mode
- `Enter` - Insert new line
- `Backspace` - Delete character before cursor
- Regular characters - Insert into buffer

### Command Mode

- `:q` - Quit (fails if modified)
- `:w` - Save file
- `:wq` - Save and quit
- `Esc` - Cancel command and return to Normal mode

## Architecture

- **`src/buffer.c/h`** - Text buffer with dynamic line management
- **`src/terminal.c/h`** - Terminal I/O and raw mode handling
- **`src/editor.c/h`** - Core editor state and rendering
- **`src/command.c/h`** - Command parsing and execution
- **`src/main.c`** - Entry point

## License

Public Domain (CC0)
