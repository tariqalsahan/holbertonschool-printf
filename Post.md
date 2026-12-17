# Reviewing Our printf With an AI: Where It Helped and Where I Had to Disagree

## 1. Introduction

At Holberton, my teammate and I wrote our own `printf` in C. The rules were strict. Everything had to compile with `-Wall -Werror -Wextra -pedantic -std=gnu89`, pass Betty, and use nothing except `write`, `malloc`, `free` and the `va_*` macros. The first task asked for `%c`, `%s` and `%%`, and the second one added `%d` and `%i`.

This follow-up project is different. Nobody wants us to fix the code. The idea is to hand the whole codebase to an AI, let it play code reviewer, and then judge how good that review actually is.

I forked our team repo to my own account so I could add my tests and notes without messing with my teammate's work. The code I looked at is what's in my fork: `main.h`, `_printf.c`, `_print_int.c` and `_putchar.c`. I didn't change a single line of it. Everything I added lives in new files: two test programs in `tests/`, the raw AI review in `AI_REVIEW.md`, and this post.

Before writing any prompt, I read every file myself so I'd have my own picture of the code first. `_printf` goes through the format string once. Normal characters go straight to `_putchar`, which is just a one-byte `write`. When it hits a `%`, it takes the next character and hands it to `handle_spec`, a static function that picks the printer. Right now there's only one printer, `print_int`. It deals with the sign, then prints the digits recursively through `print_unsigned_dec`. No `malloc`, no buffer, nothing fancy.

## 2. Focus Area

I chose **Format String Parsing & Specifier Resolution**. My teammate took a different area, so we don't overlap.

Why parsing? Because in `printf` everything starts there. The parser decides how many arguments get read and what type each one is supposed to be. If it gets a specifier wrong, the code ends up calling `va_arg` with the wrong type, or reading an argument that was never passed, and that's undefined behavior. Also, in our code the whole parser is around twenty lines, which meant I could check every claim the AI made about it, line by line.

## 3. AI Prompt

Here's the exact prompt I used. The four files were pasted where the brackets are.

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

I put the compile flags and the allowed functions in there on purpose. Without them, a reviewer will happily tell you to use `strlen`, `snprintf` or `stdio` buffering, and we're not allowed to use any of those.

## 4. Summary of AI Feedback

In short, the AI said:

- The structure is clean and making the helpers static was a good call. The README is empty, and there are two files whose names only differ by case (`POST.md` and `post.md`).
- `handle_spec` only knows `d` and `i`, so `%c`, `%s` and `%%` make the whole call return `-1`. It called this the biggest problem.
- Unknown specifiers like `%r` return `-1`, but the real printf prints them.
- A lone `%` at the end returns `-1`, which it said is "consistent with glibc".
- `INT_MIN` is handled correctly.
- No allocation means no memory problems, and `va_end` is called on every exit path.
- The recursion in `print_unsigned_dec` could be a stack problem.
- `print_int` ignores errors from `_putchar`.
- One `write` per character is slow, so it suggested a 1024-byte buffer and a table of function pointers for dispatch.

## 5. Critical Evaluation

I didn't want to judge the AI just by reading its answer, so I wrote my own tests and ran them on my fork. I split them into two programs because they have two different jobs. `tests/test_tester1.c` only checks what the project asked for: `%c`, `%s`, `%%`, `%d`, `%i` and the return values, all compared against the real `printf`. `tests/test_tester2.c` only tries to break the parser with a `NULL` format, an empty string, `%r`, `%ld`, a trailing `%`, and `INT_MIN`/`INT_MAX`. Then `tests/run_tests.sh` builds both with the project's exact flags and runs them, so anyone can get the same results with one command from the repo root.

Here's what I got (`_printf` first, then the real `printf`):

- Plain sentence: 39 and 39
- `%c` / `%s` / `%%`: -1 / -1 / -1, while printf gave 9 / 25 / 12
- `%d %i`: 21 and 21
- Three `%d` (`1 22 333`): 17 and 17
- `NULL` format: -1 (I didn't run printf on this one)
- Empty string: 0 and 0
- `INT_MIN`, `INT_MAX`, `0`: 31 and 31
- `%r`: -1, while printf gave 13
- `"abc %c def"`: -1, after it had already printed `abc ` (no printf comparison)
- `%ld`: -1, while printf gave 9
- `"hello%"`: -1, after it had already printed `hello` (no printf comparison)

With those results in hand, I sorted the AI's feedback into four groups.

### Correct and useful

**Missing `%c`, `%s`, `%%`.** The AI got this one right, and it's the finding that matters most. My first test program confirmed it: every line with `%c`, `%s` or `%%` came back as `-1`, while `%d` and `%i` matched printf. For my focus area this isn't a small gap. It means three of the five entries the parser needs just aren't there.

**`INT_MIN`.** Also right. `-(val + 1) + 1U` never negates `INT_MIN` as a signed int, and my second test program printed exactly what printf printed for `INT_MIN`, `INT_MAX` and `0`.

**Errors in `print_int`.** True, but minor. `count += _putchar(...)` will add `-1` if a write fails. Honestly, if `write` is failing on stdout, the count is not your biggest worry anymore.

### Superficial or generic

**README, file names, and a table instead of `if`s.** All true, but none of it is about how the code behaves. The `if` in `handle_spec` has exactly one condition right now, so calling it a scaling problem is advice for a codebase we don't have.

### Incorrect or misleading

**"The standard library prints unknown specifiers as they are."** I partly disagree here. glibc does print `%r` as `%r`, and that's what we compare against, so doing the same would be reasonable. But the C standard says an invalid conversion specification is *undefined behavior*. The AI took a glibc habit and presented it as the rule. For a parser that difference matters: we're allowed to choose what to do, but the choice should be written down somewhere.

**"A trailing `%` returning `-1` is consistent with glibc."** The AI said it was highly confident about this but gave no evidence at all. Standard C leaves this case undefined too. In my second test program, `_printf("hello%")` returned `-1` like the code says (after already printing `hello`), but that test alone can't tell me glibc always does the same across versions. So I'm marking this one as *not verified*, which feels more honest than the AI's "high confidence".

**Recursion as a stack risk.** This is just wrong for our code. `print_unsigned_dec` takes an `unsigned int`, so the biggest value is 4294967295, which has 10 digits. That means the recursion goes 10 calls deep at most. No system that can run our program is going to run out of stack from that. It looks like a generic "recursion is dangerous" rule applied without anyone counting.

### Unsafe or out of scope

**Adding a 1024-byte buffer.** My prompt clearly said not to optimize, and the AI did it anyway. Ignoring the instructions aside, a buffer isn't a free speed-up. It changes behavior. Right now, whatever was printed before an error is already on the screen. With a buffer, you'd have to decide what happens to the buffered text when an error shows up halfway: flush it or throw it away. That's a design decision, not just an optimization.

### What the AI missed (my own findings)

**1. Partial output before `-1`.** For me this is the most interesting parsing issue, and the AI never mentioned it. Characters get written as soon as they're read, so `_printf("abc %c def\n", 'x')` puts `abc ` on the screen and then returns `-1`. The caller gets an "error", but half the output is already out, and there's no way to know how much. My tests showed this isn't one weird case either. It happens on every error path: `"hello%"` printed `hello`, the `%r` line printed `Unknown:[` and the `%ld` line printed `Long:[`, all before returning `-1`. The AI said errors are "propagated", which is true, but it never looked at what the user actually sees when that happens.

**2. `%%` is a parser job, not a printer job.** The AI lumped `%%` together with `%c` and `%s`, but they're different. `%c` and `%s` take an argument with `va_arg`. `%%` must not take anything. In our design, everything after `%` goes to `handle_spec` along with `args`, so whoever adds `%%` later has to remember not to touch the `va_list` in that branch. That's a real point about specifier resolution, and a review that's only looking for "missing features" skips right past it.

**3. `va_list` passed by value.** The AI said our `va_list` usage is fine because `va_end` is always called. That part's true, but it missed something bigger. `_printf` passes `args` by value to `handle_spec`, which passes it to `print_int`, which calls `va_arg`. Then `_printf` keeps using `args` for the next specifier. The C standard says that once another function has called `va_arg` on a `va_list` it got this way, the caller's copy is indeterminate. On our Ubuntu x86-64 machine it works anyway, because there `va_list` is an array type and really gets passed as a pointer. In my first test program, the line with three `%d` printed `1 22 333` just fine. My guess is that on a platform where `va_list` is a plain pointer copied by value, that same line could print the first argument again. I couldn't test that, so I'm calling it a risk, not a confirmed bug. The usual fix is to pass `va_list *`. Either way, the AI calling this "correct" is exactly the kind of confident answer that hides a portability bug.

**4. Length modifiers.** `%ld` returns `-1` without reading the `long` that was passed. The project says we don't need to handle length modifiers, so that's acceptable. Still, the parser can't tell "a modifier I don't support" from plain garbage. Both get reported as the same error.

**5. Output order when mixing `_printf` and `printf`.** The first time I ran my tests, the screen looked scrambled. Lines like `Char:[String:[Percent:[` showed up before the real printf lines they were supposed to follow. The values were all fine. The reason is that `_printf` calls `write` directly, while `printf` holds its text in the `stdio` buffer and prints it later. So any program that uses both will get them out of order unless it calls `fflush(stdout)` before every `_printf`. The AI suggested adding a buffer, but it never noticed this, and it's the thing someone actually using our function would run into first.

### My suggested improvements

The rules say I can't touch the code, so I didn't apply any of these. This is what I'd bring to my teammate for the next version, most important first:

1. Add `%c`, `%s` and `%%` to `handle_spec`. Task 0 requires them, and they're the main reason the code fails my first test program. `%%` has to be handled without touching the `va_list`.
2. Pass `va_list *` instead of `va_list`. It removes the portability risk from point 3 and costs almost nothing.
3. Decide what happens on an error, and write it down. Either check the whole format before printing anything, or keep printing as we go but say clearly in the README that partial output can happen.
4. Either print unknown specifiers the way glibc does (`%r` becomes `%r`), or document that we return `-1`. Both are allowed. Leaving it undocumented is the real problem.
5. Check `_putchar` errors inside `print_int`, so the returned count is never wrong after a failed `write`.

## 6. Reflection on AI as a Reviewer

The good part: the AI found the biggest bug in seconds and explained the `INT_MIN` trick correctly. For a first look at a codebase you don't know, that's useful, and it's faster than reading everything yourself.

The weak part showed up as soon as things got low-level. It treated glibc's behavior as if it were the C standard. It applied a generic rule about recursion without counting the depth. It checked that `va_end` was there but never followed where the `va_list` actually went. And it ignored my "don't optimize" instruction because buffering is the standard advice for `printf`. Its confidence labels didn't help much either. "High confidence" was stuck on the trailing-`%` claim, which had zero evidence behind it.

What worries me most is that the wrong points sound just as sure as the right ones. If I had copied its review straight into my report, I'd be defending a wrong recursion argument right now, and I'd have completely missed the partial-output behavior.

## 7. Conclusion

I'd trust an AI reviewer for a first pass on systems code: missing features, obvious overflows, style. I wouldn't trust it on anything that depends on the C standard versus one specific implementation, on calling conventions like how a `va_list` gets passed, or on what the user sees when an error happens halfway through. Those are exactly the spots where C programs fail silently. Every claim there needs to be checked against `man 3 printf`, `man stdarg` and a small test of your own, and that checking is still on us.
