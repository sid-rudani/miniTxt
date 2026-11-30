# miniTxt

<img width="2048" height="768" alt="Sleeping Pixel Cat miniTxt Banner" src="https://github.com/user-attachments/assets/a8423337-7b9f-44af-9ac3-a6c77c09d11f" />

**A minimal terminal-based text editor written in C.**

`miniTxt` is a lightweight, terminal-based text editor built from scratch in C. It provides essential text-editing functionality through a simple terminal interface, handling raw keyboard input, cursor movement, screen rendering, and file operations without relying on external UI libraries.

## Features

- **Text Editing** – Insert and delete characters, create new lines, and edit existing text.
- **Cursor Navigation** – Move using arrow keys, Home, End, Page Up, and Page Down.
- **Scrolling** – Automatic vertical and horizontal scrolling to keep the cursor visible.
- **File Operations** – Open existing files and save changes directly to disk.
- **Status Bar** – Displays the current filename, number of lines, and modification status.
- **Unsaved Changes Protection** – Prompts for confirmation before quitting with unsaved changes.
- **Raw Terminal Mode** – Handles keyboard input directly using POSIX terminal interfaces.
- **Lightweight** – Written entirely in C with minimal dependencies.

## Getting Started

### Prerequisites

- A C compiler (GCC or Clang)
- Make
- A POSIX-compatible terminal environment

### Installation

Clone the repository:

```bash
git clone https://github.com/sid-rudani/miniTxt.git
cd miniTxt
```

Compile using Make:

```bash
make
```

Alternatively, compile manually:

```bash
gcc miniTxt.c -o miniTxt -Wall -Wextra -pedantic -std=c99
```

## Usage

Launch the editor:

```bash
./miniTxt
```

Open an existing file:

```bash
./miniTxt filename.txt
```

If no filename is provided, you can start with an empty buffer. A filename must be supplied at launch to save the file.

## Keyboard Shortcuts

| Shortcut | Action |
|---|---|
| `Arrow Keys` | Move cursor |
| `Home` | Move to beginning of line |
| `End` | Move to end of line |
| `Page Up` | Scroll one screen up |
| `Page Down` | Scroll one screen down |
| `Enter` | Insert a new line |
| `Backspace` / `Delete` | Delete character before cursor |
| `Ctrl + S` | Save changes |
| `Ctrl + Q` | Quit editor |
| `Ctrl + Q` (twice) | Force quit when unsaved changes exist |

## Technical Overview

The editor is implemented using low-level terminal and system interfaces.

Some of the core concepts explored in this project include:

- **Terminal Raw Mode:** Using `termios` to disable canonical input and terminal echo, allowing individual keystrokes to be processed.
- **ANSI Escape Sequences:** Controlling cursor positioning, screen clearing, visibility, and status bar rendering.
- **Dynamic Memory Management:** Using `malloc`, `realloc`, and `free` to manage document rows and the screen output buffer.
- **Terminal I/O:** Using `read()` and `write()` for direct terminal interaction.
- **File Handling:** Using standard C file operations to read and write document contents.
- **Text Buffer Management:** Representing the document as dynamically allocated rows and implementing insertion, deletion, and newline operations.

## Project Structure

```text
miniTxt/
├── miniTxt.c    # Editor implementation
├── Makefile     # Build configuration
└── README.md    # Project documentation
```

## Acknowledgements

This project is inspired by **[Kilo](https://github.com/antirez/kilo)**, the small terminal text editor written by [Salvatore Sanfilippo (@antirez)](https://github.com/antirez).

Kilo served as an excellent reference for understanding terminal-based text editing, raw mode, screen rendering, and keyboard input handling.

Credit goes to Salvatore Sanfilippo for the original Kilo editor and the ideas that helped shape this project.

## License

See the repository for licensing information.

---

**Built with C.**
