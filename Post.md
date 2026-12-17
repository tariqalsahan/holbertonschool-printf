# What an AI Got Right and Wrong About Our printf

## Introduction

At Holberton my teammate and I wrote our own `printf` in C. It had to compile with `-Wall -Werror -Wextra -pedantic -std=gnu89` and pass Betty, and the only functions we could use were `write`, `malloc`, `free` and the `va_*` macros. Task 0 was `%c`, `%s` and `%%`. Task 1 added `%d` and `%i`.

The follow-up project doesn't ask us to fix anything. We give the code to an AI, it reviews it, and then we decide how much of that review is actually right.

I forked our repo to my own account first, because I wanted to add tests and notes without touching the team repo. The fork has four code files: `main.h`, `_printf.c`, `_print_int.c` and `_putchar.c`. I left all of them as they were. My additions are separate files: two test programs and a script in `tests/`, the AI's full answer in `AI_REVIEW.md`, and this post.

I read the code before asking the AI anything. `_printf` walks the format string once. A normal character goes to `_putchar`, and that function is one `write` call for one byte. On a `%` it grabs the next character and passes it to `handle_spec`, which is static and decides what to print. At the moment the only thing it can print is an integer, through `print_int`, which handles the minus sign and then calls `print_unsigned_dec` recursively for the digits. There is no `malloc` in the project and no buffer.

## Focus Area

My focus area is Format String Parsing & Specifier Resolution. My teammate picked a different one so we wouldn't overlap.

I went with parsing because every other part of `printf` depends on it. The parser is what decides how many arguments get pulled out of the `va_list` and as what type. Get one specifier wrong and you call `va_arg` with the wrong type, or read an argument the caller never passed, and both of those are undefined behavior. Our parser is also small, around twenty lines, so I could check every claim the AI made about it against the actual code.

## AI Prompt

This is the exact prompt. The four files were pasted where the brackets are.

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

I put the compile flags and the allowed functions in on purpose. Without them a reviewer tends to suggest things like `snprintf` or stdio buffering, which we aren't allowed to use.

## Summary of AI Feedback

The AI liked the structure. It said the code is clean and that making the helpers static was the right choice, and it pointed out the empty README and the two files called `POST.md` and `post.md`. The point it ranked highest was that `handle_spec` only recognizes `d` and `i`, so any `%c`, `%s` or `%%` makes the whole call return `-1`.

On behavior, it said `%r` returns `-1` where the real `printf` prints it, and that a `%` at the very end returns `-1`, which it called "consistent with glibc". It confirmed `INT_MIN` is handled correctly. For memory it found nothing to worry about, since nothing is allocated and `va_end` runs on every return path.

Then came a few warnings. The recursion in `print_unsigned_dec` might be a stack problem, `print_int` doesn't check what `_putchar` returns, and one `write` per character is slow. For that last one it suggested a 1024-byte buffer, plus a table of function pointers in place of the `if` in `handle_spec`.

## Critical Evaluation

I didn't want to grade the review just by reading it, so I wrote tests. `tests/test_tester1.c` covers what the project requires: `%c`, `%s`, `%%`, `%d`, `%i`, and the return values next to the real `printf`. `tests/test_tester2.c` is me trying to break the parser on purpose with a `NULL` format, an empty string, `%r`, `%ld`, a `%` at the end and the int limits. `tests/run_tests.sh` compiles both with the project flags and runs them, so it's one command from the repo root.

Here is what came out. A plain sentence gave 39 from both functions. The `%c`, `%s` and `%%` lines all gave `-1` from `_printf`, against 9, 25 and 12 from `printf`. `%d %i` gave 21 from both, and three `%d` in one call printed `1 22 333` with 17 from both. An empty string returned 0 from both, and `INT_MIN`, `INT_MAX` and `0` on one line gave 31 from both. `%r` and `%ld` returned `-1`, where `printf` returned 13 and 9. A `NULL` format returned `-1`. Two calls returned `-1` after part of the text was already on the screen: `"abc %c def"` printed `abc ` first and `"hello%"` printed `hello` first. I didn't run the real `printf` on those last three.

With those numbers next to the review, I went through it point by point.

### Where the AI was right

The missing `%c`, `%s` and `%%` is the real problem, and the AI was right to put it first. My first test program shows it directly: every line with one of them returned `-1` while `%d` and `%i` matched `printf`. Three of the five specifiers the parser is supposed to know just aren't there, and for a parsing focus that is most of the job.

It was also right about `INT_MIN`. `-(val + 1) + 1U` gets the absolute value without ever negating `INT_MIN` as a signed int, and my second test program matched `printf` on `INT_MIN`, `INT_MAX` and `0`.

The `_putchar` errors in `print_int` are real too. `count += _putchar(...)` would add `-1` on a failed write. I don't think it matters much, because once `write` is failing on stdout the count is the least of your problems.

### Where it was true but didn't say much

The README, the two post files and the idea of a dispatch table are all fair. None of them changes what the code does, though. `handle_spec` has a single `if` today, so warning that it won't scale is advice for some future version of the code.

### Where I disagree

"The standard library prints unknown specifiers as they are." Half true. glibc prints `%r` as `%r`, and since glibc is what we compare against, copying it would make sense. The C standard calls an invalid conversion specification undefined behavior though, so there's no single correct answer, and the AI described one implementation's habit as if it were the rule. We get to choose here. Whatever we choose should be written in the README.

"A trailing `%` returning `-1` is consistent with glibc." It marked this as high confidence and gave nothing to back it up. The standard leaves this case undefined as well. My test confirms that `_printf("hello%")` returns `-1` (after printing `hello`), and that is all it confirms. Whether every glibc version does the same I can't say from one test, so I'm leaving it as not verified.

The stack warning about recursion is wrong for this code. `print_unsigned_dec` takes an `unsigned int`. The largest one is 4294967295, ten digits, so the recursion never goes deeper than ten calls. Nothing that can run this program will run out of stack over that. My guess is it saw recursion and repeated the usual warning without counting.

### Where it ignored the prompt

My prompt said not to optimize, and it suggested a 1024-byte buffer anyway. A buffer would also change behavior. Today anything printed before an error is already on the screen. With a buffer, someone has to decide what happens to buffered text when an error comes halfway through, flush it or drop it, and that decision belongs in the design.

### Things the AI didn't catch

The first one is partial output before `-1`. To me this is the most interesting parsing problem in the code, and the AI never mentioned it. Characters are written the moment they're read, so `_printf("abc %c def\n", 'x')` prints `abc ` and then returns `-1`. The caller sees an error with no idea how much already got printed. My tests show it happens on every error path: `"hello%"` left `hello` on the screen, the `%r` line left `Unknown:[` and the `%ld` line left `Long:[`. The AI did say errors are propagated, which is true. It just didn't look at what the user sees when that happens.

The second is that `%%` belongs to the parser. The AI grouped `%%` with `%c` and `%s`, but `%c` and `%s` read an argument with `va_arg` and `%%` must not read anything. In our design whatever follows `%` is sent to `handle_spec` together with `args`, so whoever adds `%%` has to remember not to touch the `va_list` in that branch. A review that only lists missing features walks right past that.

The third is the `va_list` being passed by value. The AI called the `va_list` handling correct because `va_end` is always called, and that part is fine. The problem is somewhere else. `_printf` passes `args` by value to `handle_spec`, that passes it to `print_int`, `print_int` calls `va_arg`, and afterwards `_printf` keeps using its own `args` for the next specifier. The C standard says the caller's copy is indeterminate after that. On Ubuntu x86-64 it happens to work because `va_list` is an array type there and really travels as a pointer, and my first test printed `1 22 333` correctly. On a platform where `va_list` is copied by value, I'd expect the same line could repeat the first argument. I had no way to test that, so I'm reporting it as a risk. Passing `va_list *` would remove it. When the AI calls code like this correct with confidence, that's exactly how a portability bug stays hidden.

The fourth is length modifiers. `%ld` returns `-1` and never reads the `long`. The project doesn't require length modifiers, so this is allowed. Still, from the outside you can't tell "a modifier I don't support" from plain garbage, because the parser reports both as the same error.

The last one is mixing `_printf` and `printf`. The first time I ran my tests the output looked broken, with `Char:[String:[Percent:[` on one line ahead of the `printf` output it should have come after. The numbers themselves were fine. `_printf` calls `write` right away while `printf` keeps its text in the stdio buffer until later, so a program using both gets them out of order unless it calls `fflush(stdout)` before each `_printf`. The AI talked about buffering and still missed this, even though anyone using our function next to `printf` would run into it first.

### What I'd change next

I'm not allowed to change the code in this project, so none of this is applied. It's what I'd bring to my teammate for the next version, most important first.

1. Add `%c`, `%s` and `%%` to `handle_spec`. Task 0 needs them and they're why my first test program fails. `%%` has to stay away from the `va_list`.
2. Pass `va_list *` instead of `va_list`. That removes the portability risk for almost no cost.
3. Pick a behavior for errors and document it. Either validate the whole format before printing anything, or keep printing as we go and say in the README that partial output can happen.
4. For unknown specifiers, either print them like glibc does (`%r` stays `%r`) or document that we return `-1`. Both are allowed as long as it's written down.
5. Check what `_putchar` returns inside `print_int` so the count is never off after a failed `write`.

## Reflection on AI as a Reviewer

The AI found the biggest bug in seconds and explained the `INT_MIN` trick correctly. On a codebase I didn't know, that would save real time.

It got weaker the closer it got to low-level details. It treated glibc's behavior as if it were the C standard. It warned about recursion without counting how deep it goes, checked that `va_end` was there but didn't follow where the `va_list` went, and suggested a buffer after being told not to optimize. Its confidence labels didn't help either, since the trailing `%` claim was marked high confidence with no evidence behind it at all.

What bothers me is that the wrong points read exactly like the right ones. If I had pasted its review into my report as it was, I'd now be defending the recursion argument and I wouldn't know about the partial output at all.

## Conclusion

I'd use an AI reviewer again for a first pass, to catch a missing feature or an obvious overflow. I wouldn't take its word on anything where the C standard and glibc disagree, on how a `va_list` gets passed around, or on what the user sees when an error happens halfway through a call. C programs tend to fail quietly in exactly those places, so before I believe a claim there I want to see it in `man 3 printf` or `man stdarg` and in a test I wrote myself.
