# TODO

# General
- Review test scripts in `tests/scripts`. Some were created when shl was young and useless
- Start docs
- Compiler diagnostics: many of them omit useful contextual info
- Read script from stdin


# Library

## Array
- `array::contains_sorted()` - implemented with binary_search()

## Filesystem
- `file::write(path: str, contents: str) -> bool`
- `file::append(path: str, contents: str) -> bool`
- `file::create_sym(src: str, target: str)`
- `file::set_perms(path: str, perms: int)` - set permissions
- `path::perms(path: str) -> int` - get permissions

## String
- `str::iequals(s1: str, s2: str) -> bool`

## Time
- `time::now() -> int` 
- `time::format(timestamp: int, format: str) -> str`

# Language

## Operators
- `+=` for `int`, `dec` and `str`
- `-=` for `int` and `dec`
- Ternary: `<condition> ? <true_expr> : <false_expr>`


## for
```
for ([init_expr] ; <condition_expr:bool> ; [iteration_expr])
{
  <NodeBlock>
}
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
