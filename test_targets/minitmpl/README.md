# minitmpl

A tiny text template renderer split over several files, used as a realistic
target for cbounded.
**It contains buffer overflows on purpose. Do not use it for real work.**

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
