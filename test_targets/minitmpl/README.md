# minitmpl

A tiny text template renderer split over several files, used as a realistic
target for cbounded.
**It contains buffer overflows on purpose. Do not use it for real work.**

## Intended behavior

minitmpl reads a text template, replaces its `{{ ... }}` tags and prints the
result. For example, with `name = Ada` in the vars file, `Dear {{ name }},`
becomes `Dear Ada,`.

### Structs

| Struct         | Role                                                         |
|----------------|--------------------------------------------------------------|
| `vars`         | linked list of `var` nodes, each a `key` and a heap `value`; the newest entry wins |
| `strbuf`       | growable string that collects the output                     |
| `template_ctx` | what every render call needs: the `vars` and the directory to load partials from |

### Flow

1. `main` reads the template with `read_file` and gets its directory with
   `path_dir`. Without a `VARS` argument, `default_vars_path` builds the path
   of `vars.conf`.
2. `main` sets the built-in variable `generator` with `vars_set`, then
   `vars_load` adds one variable per `key=value` line.
3. `template_render` copies plain text to the `strbuf` and passes each tag to
   `render_tag`, which picks one of:
   - `render_variable`: looks the name up with `vars_get`, runs the value
     through `filters_apply` if there is a filter, and appends it. An unknown
     variable only prints a warning, through `report_missing`.
   - `render_partial`: finds the file with `path_join`, reads it and calls
     `template_render` on it with `depth + 1`. Nesting is limited to
     `MAX_DEPTH`, so a template that includes itself ends with an error.
4. `main` prints the `strbuf` only if everything succeeded. Any other error,
   such as an unknown filter or an unclosed tag, prints a message and exits
   with 1.

## Usage

```
minitmpl TEMPLATE [VARS]
```

`VARS` defaults to `vars.conf` next to the template, with one `key=value` per
line. Lines starting with `#` are ignored.

| Tag                  | Meaning                                         |
|----------------------|-------------------------------------------------|
| `{{ name }}`         | value of a variable                             |
| `{{ name \| upper }}` | value passed through `upper`, `lower` or `quote` |
| `{{> file }}`        | render another template from the same directory |

```sh
cmake -S . -B build && cmake --build build
./build/minitmpl examples/letter.tmpl
```

## Expected findings

Overflows:

| Function         | Write     | Why                                              |
|------------------|-----------|--------------------------------------------------|
| `vars_set`       | `strcpy`  | `key[32]`; `vars_load` passes keys of any length |
| `filters_apply`  | `strcpy`  | `id[16]`; filter name can be longer              |
| `filter_quote`   | `sprintf` | allocates `strlen + 2`, needs `strlen + 3`       |
| `report_missing` | `sprintf` | `msg[64]`; message plus name can be longer       |
| `render_partial` | `path_join` | `path[128]`; directory can be longer           |

Safe, but flagged by a detector that ignores context:

| Function            | Write       | Why                                     |
|---------------------|-------------|-----------------------------------------|
| `str_dup`           | `strcpy`    | allocates `strlen + 1`                  |
| `strbuf_append`     | `strcpy`    | `strbuf_reserve` grows the buffer first |
| `strbuf_append_n`   | `memcpy`    | same                                    |
| `render_tag`        | `memcpy`    | length is checked against `TAG_MAX`     |
| `default_vars_path` | `path_join` | allocates the exact size                |
| `main`              | `vars_set`  | the key is a short literal              |

`path_join` and `vars_set` each have both a safe and an unsafe caller. The
functions `template_render`, `render_tag` and `render_partial` form a cycle.
