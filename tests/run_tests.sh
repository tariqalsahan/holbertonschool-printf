#!/bin/bash
# run from the repo root: ./tests/run_tests.sh
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 -Wno-format *.c tests/test_tester1.c -o t1 && echo "===== TESTER 1 =====" && ./t1
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 -Wno-format *.c tests/test_tester2.c -o t2 && echo "===== TESTER 2 =====" && ./t2
rm -f t1 t2
