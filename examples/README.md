# Basics

Documentation on the way, but here are the basics.

## Comments
- `#` for a single line
- `/#` and `#/` for multiple lines

## Variable Declaration
```
name := "shl";      # infer type (str)
version :int = 1;   # explicit type with value initialiser
enabled :bool;      # explicit type with default value initialiser (false)
```

|Type|Info|Default Value|
|:--|:---|:---:|
|int|Signed 64-bit integer|0|
|dec|64-bit floating-point number|0.0|
|bool|Boolean|false|
|str|String|""|

## Output
```
println("Welcome to ", name, "\nVersion: ", version);
```

Use `fmt()` to format:
```
println(fmt("{:.2f}", 3.14159)); # 3.14
```

## Arrays
Declare and initialise:
```
fruits := ["apple", "orange", "banana"];
numbers := [5, 10, 12];
```

Declare empty:

```
names :str[];
```

Append:
```
array::append(ref names, "david");  # single item
array::append(ref names, "zara", "mary"); # multiple items
array::append(ref names, ["bob", "alan"]); # append array
```

Print and sort:

```
println("Array size: ", array::size(names));

println("Before sort:", names);
array::sort(ref names);
println("After sort:", names);
```

## Loops

`while`:
```
count := 0;

while (count < 3)
{
  println("Count: ", count);
  ++count;
}
```

`for each`:
```
for (name in names) {
  println(name);
}
```

## Conditional
```
i := 5;

if (i < 5) {
  println("i < 5");
}
else if (i == 5){
  println("i == 5");
}
else {
  println("i > 5");
}
```


## Functions
Define:
```
fn foo()
{
  println("I don't return a value");
}

fn add(a: int, b: int) -> int
{
  return a + b;
}
```

- `fn` followed by function name, parameters and return type
- Return type must be defined, unless it's `void`
- Overloading not permitted

A function can be called _before_ it is defined:

```
println(add(1,2));

fn add(a: int, b: int) -> int
{
  return a + b;
}
```
