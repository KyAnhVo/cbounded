# cbounded: C Buffer Overflow detector, specialized in libc writes, WITH CONTEXT

## Why context?

The assumption that all calls to "dangerous" stdlib functions are dangerous
is not true. Consider the following:

```c
char* cpy(char* src, size_t n) 
{
    char* dest = malloc(n + 1);
    strcpy(dest, src);
    return dest;
}
```

If `n >= strlen(src)` is maintained in our codebase, this function above will 
be correct but flagged as a bug in naive "is this a strcpy" buffer overflow detector.
Standard practice of replacing most `strcpy` with `strncpy` can be helpful in 
most cases, but doing that in huge codebases is difficult. That is why we have 
to take context into consideration.

## Method

**Note:** integer overflows are ignored for now for v0.1.

### High level idea

We consider each function to have its own precondition and postcondition.
- **Precondition:** what the function needs from its caller to run safely
- **Postcondition:** what the function changes, and what's guaranteed about
these changes in terms of its inputs

For example, consider our `cpy2` function:

```c
char* cpy2(char* src, size_t n) 
{
    char* dest = malloc(n * 2);
    strcpy(dest, src);
    return dest;
}
```

The precondition is as follows:
- `strlen(src) + 1 <= n * 2`

And the postcondition is:
- `strlen(dest) == strlen(src)`
- `capacity(dest) == n * 2`

**Note:** Notice that the postcondition presumes the precondition is correct.

Now, we also set up the preconditions and postconditions for our stdlib functions
that we want to analyze, and then raise an error when a call site violate a callee's
precondition.

### How to iterate

#### Break into SCC's

Consider a graph `G = (V, E)` of function calls in program `P`, where 
- `V := {f | f is a function in program P}`, and
- `E := {(v1, v2) | v1 in V, v2 in V, v1 calls v2}`

Each recursion gives us a SCC, and thus we define a `G' = (V', E')` as
- `V' := {s | s is a maximal scc}`, and
- `E' := {(s1, s2) | s1 and s2 in V, there exists f1 in s1 and f2 in s2 s.t. (f1, f2) in E}`

Thus, the `G'` graph must be acyclic, and thus we can order it topologically and run
precondition and postcondition analysis on the scc's in such order.

#### SCC Worklist

For each scc, we run a worklist algorithm until no pre/postcondition changes anymore. A problem
with this is that, for symbolic static analysis, this may never stop:

```c
void repeat(char* dst, const char* src, unsigned n)
{
    if (n == 0) return;
    strcat(dst, src);
    repeat(dst, src, n - 1);
}
```

Thus, we have to put a hard limit on how many iterations that our worklist runs. let that limit
be `L`, then our stop condition is empty worklist or loop count exceeds `L`.
