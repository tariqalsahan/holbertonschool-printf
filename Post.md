# Reviewing Our printf With an AI: Where It Helped and Where I Had to Disagree

## 1. Introduction

At Holberton we wrote our own version of `printf` in C as a team of two. The rules were strict: compile with `-Wall -Werror -Wextra -pedantic -std=gnu89`, follow the Betty style, and use only `write`, `malloc`, `free` and the `va_*` macros. The project required `%c`, `%s` and `%%` in the first task, then `%d` and `%i` in the second.

For this follow-up project, the job was not to fix the code. I had to give the full codebase to an AI, treat it as a reviewer, and then judge its review. I forked our team repository to my own account, so I could add my own tests and notes without touching my teammate's work. The code I analyzed is the code in my fork: `main.h`, `_printf.c`, `_print_int.c` and `_putchar.c`. I did not change any of it. Everything I added is in new files: my two test programs in `tests/`, the raw AI review in `AI_REVIEW.md`, and this post.

Before I wrote the prompt, I read every file to build my own picture of the code. `_printf` walks the format string once. Normal characters go straight to `_putchar`, which is a single `write` of one byte. When it meets a `%`, it looks at the next character and passes it to `handle_spec`, a static function that decides which printer to call. The only printer is `print_int`, which handles the sign and then prints the digits recursively through `print_unsigned_dec`. There is no `malloc` and no buffer anywhere.

## 2. Focus Area

My focus area is **Format String Parsing & Specifier Resolution**. My teammate chose a different area, so we don't overlap.

I picked parsing because in `printf` everything starts there. The parser decides how many arguments to read and what type each one is. If it gets a specifier wrong, the code calls `va_arg` with the wrong type, or reads an argument that was never passed, and that is undefined behavior. In our code the whole parser is about twenty lines, so I could check every claim the AI made about it line by line.

## 3. AI Prompt

This is the exact prompt I used. I pasted the four files where the brackets are.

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

I added the compile flags and the list of allowed functions on purpose. Without them, a reviewer would happily suggest `strlen`, `snprintf` or `stdio` buffering, none of which we are allowed to use.

## 4. Summary of AI Feedback

The AI's main points were:

- The structure is clean and the static helpers are a good choice. The README is empty, and two files exist whose names differ only by case (`POST.md` and `post.md`).
- `handle_spec` only knows `d` and `i`, so `%c`, `%s` and `%%` make the whole call return `-1`. It called this the biggest problem.
- Unknown specifiers like `%r` return `-1`, while the real printf prints them.
- A trailing lone `%` returns `-1`, which it said is "consistent with glibc".
- `INT_MIN` is handled correctly.
- There is no allocation, so there are no memory problems, and `va_end` is called on every exit path.
- The recursion in `print_unsigned_dec` could be a stack problem.
- `print_int` ignores `_putchar` errors.
- One `write` per character is slow, so it suggested a 1024-byte buffer and a function-pointer table for dispatch.

## 5. Critical Evaluation

I didn't want to judge the AI from reading alone, so I wrote my own tests and ran them on my fork. I split them into two programs with two different goals. `tests/test_tester1.c` only checks what the project asked for: `%c`, `%s`, `%%`, `%d`, `%i` and the return values, compared against the real `printf`. `tests/test_tester2.c` only tries to break the parser: a `NULL` format, an empty string, `%r`, `%ld`, a trailing `%`, and `INT_MIN`/`INT_MAX`. One script, `tests/run_tests.sh`, compiles both with the project's exact flags and runs them, so anyone can repeat my results with one command from the repo root.

These were my results:

| Test | `_printf` | real `printf` |
|------|-----------|---------------|
| plain sentence | 39 | 39 |
| `%c` / `%s` / `%%` | -1 / -1 / -1 | 9 / 25 / 12 |
| `%d %i` | 21 | 21 |
| three `%d` (`1 22 333`) | 17 | 17 |
| `NULL` format | -1 | not tested |
| empty string | 0 | 0 |
| `INT_MIN`, `INT_MAX`, `0` | 31 | 31 |
| `%r` | -1 | 13 |
| `"abc %c def"` | -1 (after printing `abc `) | not tested |
| `%ld` | -1 | 9 |
| `"hello%"` | -1 (after printing `hello`) | not tested |

I sorted the AI's feedback into four groups.

### Correct and useful

**Missing `%c`, `%s`, `%%`.** The AI was right, and this is the finding that matters most. My first test program confirmed it: every line with `%c`, `%s` or `%%` returned `-1`, while `%d` and `%i` matched the real `printf`. For my focus area this is not a small gap. It means the parser's lookup has three of its five required entries missing.

**`INT_MIN`.** Also correct. `-(val + 1) + 1U` never negates `INT_MIN` as a signed int, and my second test program got the same output as `printf` for `INT_MIN`, `INT_MAX` and `0`.

**Error propagation in `print_int`.** Correct, but minor. `count += _putchar(...)` will add `-1` on a failed write. In practice, if `write` fails on stdout, the count is not the main concern anymore.

### Superficial or generic

**README, file names, and a table instead of `if`s.** These are all true, but none of them is about how the code behaves. The `if` in `handle_spec` has exactly one condition right now, so calling it a scaling problem is advice for a codebase we don't have.

### Incorrect or misleading

**"Unknown specifiers are printed as they are by the standard library."** I partly disagree. glibc does print `%r` as `%r`, which is what we compare against, so making the same choice would be reasonable. But the C standard says an invalid conversion specification is *undefined behavior*. The AI presented a glibc habit as if it were the rule. For a parser, this difference matters: we are allowed to choose, but the choice should be documented.

**"A trailing `%` returning `-1` is consistent with glibc."** The AI marked this as high confidence, but it gave no evidence. Standard C again leaves it undefined. In my second test program, `_printf("hello%")` returned `-1` as the code says (after already printing `hello`), but I cannot confirm from this test alone that glibc always behaves the same across versions. I'm leaving this one as *not verified*, which is more honest than the AI's "high confidence".

**Recursion as a stack risk.** This is wrong for this code. `print_unsigned_dec` gets an `unsigned int`, so the largest value is 4294967295, which has 10 digits. The deepest the recursion can go is 10 calls. That is not a real stack concern on any system that can run our program. It looks like a generic "recursion is dangerous" rule applied without counting.

### Unsafe or out of scope

**Adding a 1024-byte buffer.** My prompt said not to optimize, and the AI did it anyway. Apart from ignoring the instructions, a buffer changes behavior. Right now, what was written before an error is already on the screen. With a buffer, a mid-string error would also have to decide whether to flush or throw away what is already buffered. That is a design decision, not a free speed-up.

### What the AI missed (my own findings)

**1. Partial output before `-1`.** This is the most interesting parsing issue, and the AI did not mention it. Characters are written as soon as they are read, so `_printf("abc %c def\n", 'x')` puts `abc ` on the screen and then returns `-1`. The caller gets "error" but the output is already half printed, and there is no way to know how much. My tests showed it is not one special case: it happens on every error path. `"hello%"` printed `hello`, the `%r` line printed `Unknown:[` and the `%ld` line printed `Long:[`, each before returning `-1`. The AI said errors are "propagated", which is true, but it never looked at what the user actually sees when they are.

**2. `%%` is a parser job, not a printer job.** The AI put `%%` in the same group as `%c` and `%s`. They are different. `%c` and `%s` consume an argument with `va_arg`; `%%` must not consume anything. In our design, everything after `%` goes to `handle_spec` together with `args`. Whoever adds `%%` later has to remember not to touch the `va_list` in that branch. That is a design point about specifier resolution that a reviewer focused on "missing features" skips.

**3. `va_list` passed by value.** The AI said the `va_list` usage is correct because `va_end` is always called. That part is true, but it missed something bigger. `_printf` passes `args` by value to `handle_spec`, which passes it to `print_int`, which calls `va_arg`. Then `_printf` keeps using `args` for the next specifier. The C standard says that after another function calls `va_arg` on a `va_list` it received this way, the caller's copy is indeterminate. On our Ubuntu x86-64 machine it works, because there `va_list` is an array type and is really passed as a pointer. In my first test program, the line with three `%d` printed `1 22 333` correctly. I believe that on a platform where `va_list` is a plain pointer copied by value, the same line could print the first argument again, but I couldn't test that, so I'm stating it as a risk, not a confirmed bug. The usual fix is to pass `va_list *`. Either way, the AI calling this "correct" is the kind of confident answer that would hide a portability bug.

**4. Length modifiers.** `%ld` returns `-1` without reading the `long` that was passed. The project says we don't have to handle length modifiers, so this is acceptable. Still, the parser can't tell "a modifier I don't support" apart from "garbage", and both are reported as the same error.

**5. Output order when mixing `_printf` and `printf`.** When I first ran my tests, the screen looked scrambled: lines like `Char:[String:[Percent:[` appeared before the real `printf` lines they were supposed to follow. Nothing was wrong with the values. `_printf` calls `write` directly, while `printf` keeps its text in the `stdio` buffer until later. So any program that uses both will see them out of order unless it calls `fflush(stdout)` before every `_printf`. The AI suggested adding a buffer, but it never noticed this interaction, which is the one a user of our function would actually run into.

### My suggested improvements

The project rules say I must not change the code, so I did not apply any of these. They are what I would propose to my teammate for the next version, in order of importance:

1. **Add `%c`, `%s` and `%%` to `handle_spec`.** This is required by task 0 and is the main reason the code fails my first test program. `%%` must be handled without touching the `va_list`.
2. **Pass `va_list *` instead of `va_list`.** This removes the portability risk from point 3 at almost no cost.
3. **Decide and document what happens on an error.** Either check the whole format before printing anything, or keep printing as we go but say clearly in the README that partial output is possible.
4. **Print unknown specifiers like glibc does** (`%r` → `%r`), or document that we return `-1`. Both are allowed; leaving it undocumented is the real problem.
5. **Check `_putchar` errors inside `print_int`** so the returned count is never wrong after a failed `write`.

## 6. Reflection on AI as a Reviewer

The good side: the AI found the biggest bug in seconds and explained the `INT_MIN` trick correctly. For a first pass over a new codebase, that's useful, and it's faster than reading it myself.

The weak side was clearest at a low level. It treated glibc behavior as the C standard. It applied a generic rule about recursion without counting the depth. It checked that `va_end` was there but didn't follow where the `va_list` went. And it ignored my "don't optimize" instruction because buffering is the standard advice for `printf`. Its confidence labels didn't help much either: "high confidence" was attached to the trailing-`%` claim, which had no evidence.

The risky part is that the wrong points sound just as sure as the right ones. If I had copied its review into my report, I would have defended a wrong recursion argument and missed the partial-output behavior completely.

## 7. Conclusion

I would trust an AI reviewer for a first pass on systems code: missing features, obvious overflows, style. I would not trust it on anything that depends on the C standard versus one implementation, on calling conventions such as how `va_list` is passed, or on what the user sees when an error happens halfway through. Those are exactly the places where C programs fail silently. Every claim there needs to be checked against `man 3 printf`, `man stdarg` and a small test, and that checking is still the human's job.
