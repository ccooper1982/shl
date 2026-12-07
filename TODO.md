# TODO

# Library

## General
- `prompt(msg: str) -> str` - read user input

## Array
- `array::size()`
- `array::is_empty()`
- `array::contains()`
- `array::sort(array: T[])`
- `array::intersect(a: T[], b: T[]) -> T[]`

## Filesystem
- `path::list(path: str, filename_only: bool = true) -> str[]` - not recursive
- `file::create_sym(src: str, target: str)`
- `file::set_perms(path: str, perms: int)` - set permissions
- `path::perms(path: str) -> int` - get permissions

## String
- `str::is_empty(s: str) -> bool`
- `str::size(s: str) -> int`
- `str::split(s: str[], delim: str) -> str[]`
- `str::join(s: str[], delim: str) -> str`
- `str::trim(s: str) -> str`
- `str::iequals(s: str) -> bool`
- `str::contains(s: str, value: str) -> bool`

## Time
- `time::now() -> int` 
- `time::format(timestamp: int, format: str) -> str`

# Language

## Operators
- `+=` for number primitives and string, probably arrays too
- `-=` for number primitives

## Diagnostic Messages
- Many of them are pretty cack, omitting useful contextual info

## for
```
for ([init_expr] ; <condition_expr:bool> ; [iteration_expr])
{
  <NodeBlock>
}
```

## Associative
Map:
- Implemented with `std::map`
- Denoted with `{` and `}`

```
contacts := {
  "john": ["12345", "16 Smith Drive"],
  "david": ["6789", "16 Park Street"]
};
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
