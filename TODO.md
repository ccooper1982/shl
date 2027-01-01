# TODO

# Continuous
- Compiler diagnostics: many of them omit useful contextual info


# 0.1.1
- [x] Fix handling of scalar and array in assigment and function arguments
- [x] Add operator `=~` for convenient regular expression boolean search
- [x] Not allowing user defined types, remove related code


# 0.2.0
- [x] Read script from stdin
- [x] Add `continue` 
- [ ] Add `break`
- [ ] Introduce the GCC and Clang CI matrix
- [ ] Processes
  - [ ] Use RAII to ease resource management
  - [ ] Handle SIGPIPE
  - [ ] Calls to these functions do not handle errors:
  ```
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_adddup2(...);
  posix_spawn_file_actions_addclose(...);
  ```


# 0.3.0

- `include` scripts

`foo_lib.shl`:
```
username := "abc";

fn foo()
{
  # use `username` here
}
```

`foo.shl`:
```
include "foo_lib.shl"

foo();

# cannot access `username` from here
```



# 0.4.0
- `for` loop with `range()`
- `range(start: int, stop: int, step: int = 1) -> Range`
```
for(i in range(0, 100)) {
}

for(i in range(0, 100, 2)) {
}

for (i in range(10, 0, -1)) {
}

for(i in range(0, array::size(foo_array))) {
}
```
- Perhaps: `range(array: T[], start: int = 0, stop: int = array::size(array), step: int = 1) -> Range`
```
strs := ["a", "b", "c"];

for(value in range(strs)) {
 # "a", "b", "c"
}

for(i in range(strs, array::size(strs), 0, -1)) {  
  # "c", "b", "a"
}
```
- `range()` returns a `Range` object so it can be stored:
```
ranger := range(strs);

if (descending) {
  ranger = range(strs, array::size(strs), 0, -1));
}

for (val in ranger) {
}
```


# Backlog

## Switch

- `case` expression only supporting literals
- No implicit fallthrough
- Reject duplicate case values
- Mandatory braces around case bodies

```
value := get_value();
switch (value)
{
case 0:
case 1:
  {
    # block
  }
default:
  {
    # block
  }
}
```

## if
- Allow initial expression, similar to C++
```
if (x := foo() ; x > 4) {

}
```

## Array
- `array::contains_sorted()` - implemented with binary_search()

## Filesystem
- `file::create_sym(link_path: str, target: str)`
- `file::set_perms(path: str, perms: int)` - set permissions
- `path::perms(path: str) -> int` - get permissions

## String
- `str::iequals(s1: str, s2: str) -> bool`
- `str::reserve(s: str, size: int)`

## Time
- `time::now() -> int` 
- `time::format(timestamp: int, format: str) -> str`

## Associative Container
- Implement with `std::map`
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
