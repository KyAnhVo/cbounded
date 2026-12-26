# Test cases

These are AI-generated C projects used to run tests on.

1. **Acyclic call graphs (`acyclic_test`)**: buffer writes reached through
   chains of helper functions, with no recursion.
2. **Cyclic call graphs (`cyclic_test`)**: buffer writes inside self-recursive
   and mutually recursive functions.
3. **Small project, real thing (`minitmpl`)**: a tiny text template renderer
   split over several files, with intentional buffer overflows.
