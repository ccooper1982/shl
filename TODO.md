# TODO

# General
- Read script from stdin
- Start docs
- Compiler diagnostics: many of them omit useful contextual info

# Library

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

## Operators
- `+=` for `int`, `dec` and `str`
- `-=` for `int` and `dec`
- Ternary: `<condition> ? <true_expr> : <false_expr>`

### `return if`
- `return [return_expr] if (<condition>);`
- if `<condition>` is `true`, `return_expr` is executed (if present), otherwise continue execution

```
fn get_response(code: int, request: str) -> str
{
  return "Bad request" if (code == 400);
  return "Auth failed" if (code == 401);
  return "Forbidden" if (code == 403);
  return "Not found" if (code == 404);

  return process_request(request);
}

fn process_file(path: str)
{
  return if (!path::exists(path));
  return if (!path::is_file(path));

  println("Processing ", path);
}
```

## Deduce function return type
The return type of a non-void function is explicit:

```
fn get_value() -> int
{
  return 42;
}
```

May be useful to deduce the return type:

`int`:
```
fn get_value()
{
  return 42;
}
```

But it means parsing the function body.

Error:
```
fn get_value()
{
  if (blah) {
    return 42;
  }
  else {
    return "42";
  }  
}
```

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
