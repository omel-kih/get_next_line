<div align="center">

  <img src="assets/get_next_line_demo.gif" width="100%" alt="Animated get_next_line reading and stash workflow" />

  <h1>get_next_line</h1>
  <p><strong>One call. One line. No lost bytes.</strong></p>
  <p>A line-by-line reader built with C, file descriptors, and dynamic memory management.</p>

  <p>
    <img src="https://img.shields.io/badge/language-C-00599C?style=for-the-badge&logo=c&logoColor=white" alt="Language C" />
    <img src="https://img.shields.io/badge/42-Network-000000?style=for-the-badge&logo=42&logoColor=white" alt="42 Network" />
    <img src="https://img.shields.io/badge/project-get__next__line-168B78?style=for-the-badge" alt="get_next_line" />
    <img src="https://img.shields.io/badge/POSIX-read%28%29-blue?style=for-the-badge" alt="POSIX read" />
  </p>

  <p>
    <a href="#-overview">Overview</a> ·
    <a href="#-how-it-works">How it works</a> ·
    <a href="#-memory-management">Memory management</a> ·
    <a href="#-bonus">Bonus</a> ·
    <a href="#-getting-started">Getting started</a>
  </p>
</div>

---

## The life of a line

A call to `read()` does not guarantee a complete line. It returns bytes. The job of `get_next_line` is to remember those bytes, find the line boundary, return one line, and preserve everything that belongs to the next call.

**get_next_line** is a 42 / 1337 C project that reads from a file descriptor one line at a time. Each returned line includes its terminating newline (`\n`) when one exists. If the file ends without a final newline, the remaining content is returned as the last line.

The challenge is managing data across multiple calls:

- A read can stop in the middle of a line.
- One read can contain several lines.
- Bytes after the first newline must be preserved.
- The amount of data needed for a line is not known in advance.

This implementation handles that with a persistent **stash**, explicit memory-state tracking, and dynamic allocation.

## 🧩 Overview

| Component | Implementation |
|:--|:--|
| Language | C |
| Main function | `char *get_next_line(int fd)` |
| Input | File descriptor |
| Reading mechanism | `read()` |
| Line delimiter | `\n` |
| Persistent state | Static `t_data` structure |
| Memory management | Dynamic allocation, compaction, and resizing |
| Default `BUFFER_SIZE` | `4096` |
| Bonus | Multiple file descriptors with separate states |

### Function contract

```c
char *get_next_line(int fd);
```

Each successful call returns one newly allocated line. The caller must `free()` the returned string. When no more data remains, the function returns `NULL`.

## 🧠 How it works

The central rule is simple: **never discard bytes that have already been read but do not belong to the line being returned.**

Imagine the input contains:

```text
Hello
World
42 Network
```

With `BUFFER_SIZE = 12`, one call to `read()` can receive these first twelve bytes:

```text
Hello\nWorld\n
```

The current call returns only `Hello\n`. The bytes `World\n` stay in the stash and are used by the next call. The implementation must not read them again from the file because the file offset has already moved forward.

### Reading pipeline

```mermaid
flowchart TD
    A[ get_next_line fd ] --> B{Existing stash?}
    B -->|Yes| C[Search unread bytes for newline]
    B -->|No| F[Allocate temporary buffer]
    C -->|Found| D[Extract one line]
    C -->|Not found| F
    F --> G[read fd]
    G --> H{Read result}
    H -->|Bytes read| I[Store bytes in stash]
    I --> J[Search for newline]
    J -->|Found| D
    J -->|Not found| G
    H -->|EOF| K{Unread bytes remain?}
    K -->|Yes| L[Return final line]
    K -->|No| M[Return NULL]
    H -->|Error| N[Clean state and return NULL]
    D --> O[Advance start; preserve remainder]
    O --> P[Return allocated line]
```

### Execution, step by step

1. **Check existing data.** `baqi_data()` searches the unread portion of the stash before another system call is made. If a newline is already there, the line can be returned immediately.
2. **Read more bytes.** If no complete line is available, `l_class()` calls `read(fd, buff, BUFFER_SIZE)` in a loop.
3. **Store the bytes.** `store_data()` chooses whether to append, compact, or grow the stash.
4. **Find the boundary.** `is_new_line()` searches the unread region for `\n`.
5. **Extract one line.** `len_create()` allocates the output string, copies the line, and advances `start`.
6. **Preserve the rest.** Bytes after the extracted line remain in the stash for the next call.
7. **Handle EOF.** If `read()` returns `0`, remaining unread bytes are returned as the final line. If nothing remains, the function returns `NULL`.

## 🗃️ Memory management

The stash is not managed as an ordinary string. Four fields describe exactly where valid data lives and how much memory is available:

```c
typedef struct s_data
{
    char    *stash;
    ssize_t start;
    ssize_t end;
    ssize_t capacity;
}   t_data;
```

| Field | Meaning |
|:--|:--|
| `stash` | Dynamically allocated memory containing buffered bytes |
| `start` | Index of the first unread byte |
| `end` | Index immediately after the last stored byte |
| `capacity` | Allocated capacity of the stash |

The important region is `[start, end)`: these are the bytes that have not yet been returned.

```text
0                 start                 end             capacity
|-------------------|--------------------|------------------|
|   Consumed bytes  |    Unread bytes    |    Free space    |
|-------------------|--------------------|------------------|
```

- Before `start`: bytes already returned to the caller; they can be reused.
- From `start` up to `end`: unread bytes that must be preserved.
- From `end` to `capacity`: currently available space at the end of the allocation.

Advancing `start` lets the program consume data without immediately shifting the rest of the stash.

## 📦 The three storage strategies

`store_data()` decides how to fit each new read into the current stash. It uses three strategies, in this order.

### 1. Append — use free space at the end

When the end of the stash has enough room, new bytes are copied directly:

```c
if (read_size <= data->capacity - data->end)
{
    stash_copy(&data->stash[data->end], buff, read_size);
    data->end += read_size;
}
```

This path does not require another allocation.

### 2. Compact — reuse consumed space

The end may be full even though the beginning contains bytes that have already been returned. When the total capacity is enough for the unread data plus the new bytes, `data_move()` shifts the unread bytes to index `0`, appends the new bytes, then resets `start` to `0`.

```text
Before: | consumed |      unread      | no free space |
After:  |      unread      |       free space       |
```

This avoids growing the allocation when existing capacity can be reused.

### 3. Grow — allocate a larger stash

If appending and compacting are not enough, `store_data()` calculates a larger capacity. The candidate starts at `32` and doubles until it can contain both the unread bytes and the newly read bytes:

```c
x = 32;
while (read_size + (data->end - data->start) > x)
    x *= 2;
```

`re_stash()` then allocates the new memory, copies the unread bytes, appends the new bytes, and updates the stash state.

For example, if the required space is `70` bytes:

```text
32  →  64  →  128

Selected capacity: 128 bytes
```

### Storage decision flow

```mermaid
flowchart TD
    A[New bytes arrive] --> B{Enough space after end?}
    B -->|Yes| C[Append]
    B -->|No| D{Enough room after compaction?}
    D -->|Yes| E[Move unread bytes to index 0]
    D -->|No| F[Calculate larger capacity]
    F --> G[Allocate new stash]
    G --> H[Copy unread bytes]
    H --> I[Append incoming bytes]
    C --> J[Update end]
    E --> J
    I --> J
```

**Append when possible. Compact when useful. Grow only when necessary.**

## 🧱 Function architecture

| Function | Responsibility |
|:--|:--|
| `get_next_line()` | Validates the descriptor and coordinates the reading state |
| `baqi_data()` | Checks whether the existing unread stash already contains a line |
| `l_class()` | Runs the `read()` loop and handles EOF or read errors |
| `store_data()` | Chooses append, compaction, or growth |
| `data_move()` | Moves unread bytes to the beginning of the stash |
| `re_stash()` | Allocates a larger stash and preserves unread data |
| `len_create()` | Allocates a line, copies its bytes, and advances `start` |
| `is_new_line()` | Finds the next newline in a given byte range |
| `stash_copy()` | Copies a known number of bytes and adds a null terminator |
| `clean_all()` | Frees temporary and persistent allocations and resets the state |

## 🔀 Bonus — Multiple file descriptors

The mandatory version keeps one persistent state:

```c
static t_data data;
```

That is enough for one reading stream. But when two files are read alternately, each file needs its own stash. Otherwise, bytes from one stream could be mixed with bytes from another.

The bonus version uses an array of states:

```c
static t_data data[FD_MAX];
```

The header defines `FD_MAX` as `1024` by default. Each descriptor uses its own slot, `data[fd]`, with independent `stash`, `start`, `end`, and `capacity` values.

```mermaid
flowchart TD
    A[get_next_line fd] --> B[data fd]
    B --> C{Descriptor index}
    C -->|fd 3| D[data 3 — stash A]
    C -->|fd 4| E[data 4 — stash B]
    C -->|fd 5| F[data 5 — stash C]
```

The bonus implementation also checks that `fd` is non-negative and smaller than `FD_MAX` before indexing the array.

## ⚙️ Getting started

### Requirements

- A C compiler such as `cc` or `gcc`.
- A Unix-like environment.
- POSIX support for `read()`.

### Compile the mandatory part

To compile the implementation into object files with a custom buffer size:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
    -c get_next_line.c get_next_line_utils.c
```

To create an executable, link the two project source files with your own test `main.c`:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
    main.c get_next_line.c get_next_line_utils.c -o gnl
```

The header sets the default `BUFFER_SIZE` to `4096`. The `-D` option overrides it at compile time.

### Compile the bonus part

Use the bonus source files instead of the mandatory source files:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
    main.c get_next_line_bonus.c get_next_line_utils_bonus.c -o gnl_bonus
```

Do not compile the mandatory and bonus implementations into the same executable: they define the same function and helper names.

### Usage example

```c
#include "get_next_line.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    int     fd;
    char    *line;

    fd = open("sample.txt", O_RDONLY);
    if (fd < 0)
        return (1);
    while ((line = get_next_line(fd)) != NULL)
    {
        printf("%s", line);
        free(line);
    }
    close(fd);
    return (0);
}
```

Every returned line is allocated by the function, so the caller must release it with `free()`.

## 🧪 Testing checklist

| Test | What it checks |
|:--|:--|
| Empty file | EOF with no unread bytes |
| One line ending in `\n` | Normal extraction |
| Final line without `\n` | Returning remaining bytes at EOF |
| Several short lines | Repeated calls and preserved data |
| Several lines in one read | Correct handling of leftover bytes |
| Line longer than `BUFFER_SIZE` | Stash growth |
| `BUFFER_SIZE=1` | Reading one byte at a time |
| Different buffer sizes | Compile-time configurability |
| Invalid descriptor | Input validation |
| Interleaved descriptors | Bonus state isolation |

Useful debugging tools:

- **Valgrind** — checks for leaks and invalid memory accesses.
- **AddressSanitizer** — helps detect memory errors during execution.
- **GDB** — inspect `stash`, `start`, `end`, and `capacity` while stepping through the code.

## 📁 Project structure

```text
get_next_line/
├── get_next_line.c
├── get_next_line.h
├── get_next_line_utils.c
├── get_next_line_bonus.c
├── get_next_line_bonus.h
├── get_next_line_utils_bonus.c
├── assets/
│   └── get_next_line_demo.gif
└── README.md
```

## ✨ What this project teaches

- **File descriptors:** reading from files and standard input with `read()`.
- **Static variables:** keeping state between function calls.
- **Dynamic memory:** allocating, resizing, and freeing storage safely.
- **Buffer management:** understanding consumed, unread, and free regions.
- **Data preservation:** returning one line without losing bytes belonging to later calls.
- **EOF handling:** returning a final line even when it has no trailing newline.
- **Independent state:** managing multiple file descriptors in the bonus part.

The key lesson is that **reading bytes and returning lines are different jobs**. A read can bring more data than the current call needs, so a correct line reader must preserve the difference.

## 📚 Resources

- [42 Network](https://42.fr/)
- [`read(2)` — Linux manual](https://man7.org/linux/man-pages/man2/read.2.html)
- [`malloc(3)` — Linux manual](https://man7.org/linux/man-pages/man3/malloc.3.html)
- [POSIX `read()` specification](https://pubs.opengroup.org/onlinepubs/9799919799/functions/read.html)

## 🤖 AI Usage

AI was used as a learning aid to clarify concepts related to file descriptors, static variables, dynamic memory allocation, buffer management, and the behavior of `read()`. The focus was on understanding the reasoning behind the implementation and the responsibility of each helper function.

---

<div align="center">
  <h3>Read. Preserve. Return.</h3>
  <p><strong>One call. One line. No lost bytes.</strong></p>
  <sub>Built with C · 42 Network · 1337</sub>
  <br />
  <a href="https://github.com/omel-kih/get_next_line">Back to repository</a>
</div>
