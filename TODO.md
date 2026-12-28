# TODO

# General
- Introduce a GCC 15 and Clang CI build matrix. Ensure the release build configuration is continuously tested during development
- Compiler diagnostics: many of them omit useful contextual info
- Read script from stdin

# Library

## Processes
- Tidy: use RAII to ease resource management
- Handle SIGPIPE
- Calls to these functions do not handle errors:
```
posix_spawn_file_actions_init(&actions);
posix_spawn_file_actions_adddup2(...);
posix_spawn_file_actions_addclose(...);
```

## Array
- `array::contains_sorted()` - implemented with binary_search()

## Filesystem
- `file::create_sym(src: str, target: str)`
- `file::set_perms(path: str, perms: int)` - set permissions
- `path::perms(path: str) -> int` - get permissions

## String
- `str::iequals(s1: str, s2: str) -> bool`

## Time
- `time::now() -> int` 
- `time::format(timestamp: int, format: str) -> str`

# Language

## include

`foo.shl`:
```
a := "abc";

fn foo()
{
  # use a here
}
```

```
include "foo_lib.shl"

foo();

# cannot access a from here
```

- Only functions from included files are visible

## for

Either a traditional:
```
for ([init_expr] ; <condition_expr:bool> ; [iteration_expr])
{
  <NodeBlock>
}
```

or use existing foreach:

```
for ([var_decl] in range(min, max))
{
  <NodeBlock>
}

for(i in range(0, 100)) {}
for(i in range(0, array::size(foo_array))) {}
```

## Associative Container
- Implemented with `std::map`
- Denoted with `{` and `}`

```
contacts := {
  "john": ["12345", "16 Smith Drive"],
  "david": ["6789", "16 Park Street"]
};

for (name, details in contacts)
{
  for (detail in details) {
  
  }
}
```

```
contacts := {
  "john" : {"dob":"10-10-1990", "post_code":"abc def", "city":"London"}
};

for (name, details in contacts)
{
  for (key, value in details) {
  
  }
}
```
