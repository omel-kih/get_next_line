*This project has been created as part of the 42 curriculum by omel-kih.*

# get_next_line

## Description

`get_next_line` is a C project from the 42 CC. The goal is to write a function that reads a file descriptor line by line.

The function returns one line at each call, including the newline character (`\n`) when it exists. It works with files and standard input, and handles different `BUFFER_SIZE` values.

The project also introduces static variables, dynamic memory allocation, file descriptors, and buffer management.

## Instructions

### Compilation

Compile the mandatory part:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
get_next_line.c get_next_line_utils.c
```

To use a different buffer size, change the value of `BUFFER_SIZE`.

### Usage

Include the header in your C file:

```c
#include "get_next_line.h"
```

Call the function to read one line at a time:

```c
char *line;

line = get_next_line(fd);
while (line)
{
    printf("%s", line);
    free(line);
    line = get_next_line(fd);
}
```

The returned line must be freed after use.

### Bonus

The bonus part supports multiple file descriptors simultaneously by maintaining an independent reading state for each file descriptor.

Compile the bonus files using their corresponding source files.

## Algorithm

The project uses a static stash buffer to preserve data between function calls.

### Stash Management

The stash is managed using three variables:

- `start`: Indicates the beginning of the unread data.
- `end`: Indicates the position where new data can be appended.
- `capacity`: Represents the total allocated size of the stash.

This approach allows the implementation to reuse available space, track unread data efficiently, and avoid unnecessary memory allocations and copying.

### Reading Process

1. **Read:** Data is read from the file descriptor into a temporary buffer using `read()`.
2. **Store:** The read data is stored in a dynamically allocated stash.
3. **Search:** The stash is checked for a newline character (`\n`).
4. **Extract:** If a newline is found, the function extracts the line and returns it.
5. **Preserve:** Any remaining data after the extracted line stays in the stash for the next call.
6. **Repeat:** If no newline is found, the function continues reading until it finds one or reaches EOF.

### Algorithm justification

Using a stash allows the function to preserve unread data between calls without losing information.

Instead of reading one character at a time, the function reads chunks of `BUFFER_SIZE` bytes. This reduces the number of `read()` calls and makes the implementation more efficient.

Dynamic memory allocation allows the stash to grow when a line is larger than the initial buffer size.

For the bonus part, an array of `t_data` structures maintains a separate stash and reading state for each file descriptor. This allows multiple files to be read independently and in an interleaved order.

## Resources

- 42 get_next_line Subject
- Linux read() Manual
- C Programming Language Reference

## AI Usage

AI was used to understand file descriptors, static variables, buffer management, dynamic memory allocation, and the `read()` function. It also helped clarify the stash algorithm.
