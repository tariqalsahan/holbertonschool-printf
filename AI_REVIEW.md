# AI Code Review – printf (raw record)

Codebase: team repo `holbertonschool-printf` (files: `main.h`, `_printf.c`, `_print_int.c`, `_putchar.c`). Code was not modified.

## Exact prompt

```
You are reviewing a C codebase from a Holberton School project: a custom
implementation of printf called _printf. All the source and header files are
pasted below.

Act only as a code reviewer. Do not rewrite the code, do not optimize it and do
not give me fixed versions of any function.

Give me feedback on:
1. Code structure and readability
2. Logical correctness compared to the standard printf
3. Memory safety and low-level concerns
4. Edge cases and undefined behavior
5. Efficiency and architectural decisions

Context: the code is compiled on Ubuntu 20.04 with
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 -Wno-format *.c
The only allowed functions are write, malloc, free, va_start, va_end, va_copy
and va_arg. The project requires %c, %s, %% (task 0) and %d, %i (task 1).

For every point, tell me how confident you are.

[main.h]
[_printf.c]
[_print_int.c]
[_putchar.c]
```

## AI response

**1. Structure and readability (high confidence)**
The code is small and easy to follow. `_printf` walks the format string once, and anything after a `%` is sent to `handle_spec`, which picks a printer. Making `handle_spec` and `print_unsigned_dec` `static` is good, since they are internal helpers. Comments follow the Betty doc style. The README is empty and there are two blog files that differ only by case (`POST.md` and `post.md`), which is confusing on case-insensitive file systems.

**2. Logical correctness (high confidence)**
- `handle_spec` only recognizes `d` and `i`. Every other specifier returns `-1`, so `%c`, `%s` and `%%` – which are required by task 0 – make the whole call fail. This is the most important problem in the codebase.
- Unknown specifiers such as `%r` also return `-1`. The standard library prints them as they are (`%r`), so the behavior differs from printf.
- A format that ends with a lone `%` returns `-1`. This is consistent with glibc.
- `print_int` handles `INT_MIN` correctly: `-(val + 1) + 1U` avoids negating `INT_MIN` as a signed int, which would overflow.

**3. Memory safety (high confidence)**
There is no dynamic allocation, so there are no leaks or ownership problems. All writes go through `_putchar`, which writes one byte from a local variable. `va_end` is called on every return path, including the error paths, which is correct.

**4. Edge cases (medium confidence)**
- `format == NULL` returns `-1`, matching common printf behavior.
- An empty format returns `0`.
- `print_unsigned_dec` is recursive. Recursion in a printing function can be a concern on systems with a small stack; an iterative version would be safer.
- Errors from `write` are propagated in `_printf`, but inside `print_int` the return values of `_putchar` are added to `count` without checking for `-1`, so on a write error the count could be off.

**5. Efficiency and architecture (medium confidence)**
Each character is printed with its own `write` system call. For long outputs this is slow, because a system call is expensive compared to copying a byte into memory. A local buffer (for example 1024 bytes) flushed when full and at the end would reduce the number of system calls a lot. The `if`-based dispatch in `handle_spec` will get long as more specifiers are added; a table of `{char, function pointer}` pairs would scale better.
