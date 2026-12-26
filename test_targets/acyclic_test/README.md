# acyclic_test

Buffer writes reached through chains of helper functions, with no recursion.
Each `*_ok` function is safe, and each `*_bad` function overflows on purpose.
