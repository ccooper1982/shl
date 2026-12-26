# Reference Parameters

By default, function arguments are passed by value. Changes made to a parameter within a function do not affect the corresponding variable in the caller.

Reference parameters allow a function to directly modify a variable belonging to the caller.

## Defining a reference parameter

A reference parameter is defined by placing the `ref` keyword before the parameter's type.

```shl
fn increment(value: ref int) {
    value += 1;
}
```

When calling the function, the `ref` keyword must also be specified before the argument.

```shl
number := 10;

increment(ref number);

assert(number == 11);
```

Changes made to `value` within the function are reflected in `number`.

!!! important "Explicit references"
    The `ref` keyword is required both in the parameter definition and at the call site. This makes it explicit to the reader that the function may modify the supplied variable.

## Passing by value versus reference

Consider the following two functions:

```shl
fn increment_value(value: int) {
    value += 1;
}

fn increment_ref(value: ref int) {
    value += 1;
}
```

Although both functions modify their parameter, their behaviour differs.

```shl
number := 10;

increment_value(number);
assert(number == 10);

increment_ref(ref number);
assert(number == 11);
```

The first function modifies a local copy of the value. The second modifies the caller's variable.

## Reference arguments

An argument passed by reference must refer to an existing variable of the appropriate type.

```shl
number := 10;

increment_ref(ref number);
```

Literal values and temporary expressions cannot be passed by reference.

```shl
increment_ref(ref 10);         # Invalid.
increment_ref(ref (number + 1)); # Invalid.
```

The `ref` keyword cannot be omitted when calling a function that expects a reference parameter.

```shl
increment_ref(number); # Invalid.
```

Similarly, an argument cannot be passed by reference to a parameter that expects a value.

```shl
increment_value(ref number); # Invalid.
```

## Combining value and reference parameters

A function can accept both value and reference parameters.

```shl
fn increase(value: ref int, amount: int) {
    value += amount;
}

number := 10;
increase(ref number, 5);

assert(number == 15);
```

Only parameters defined using `ref` can directly modify the corresponding variables in the caller.

## Multiple reference parameters

A function can accept multiple reference parameters.

For example, the following function exchanges the values of two variables:

```shl
fn swap(a: ref int, b: ref int) {
    temp := a;

    a = b;
    b = temp;
}

first := 10;
second := 20;

swap(ref first, ref second);

assert(first == 20);
assert(second == 10);
```

## Reference parameters and arrays

Arrays can also be passed by reference, allowing a function to modify the caller's array.

```shl
fn append_number(numbers: ref int[], number: int) {
    array::append(ref numbers, number);
}

numbers := [1, 2, 3];

append_number(ref numbers, 4);

assert(numbers == [1, 2, 3, 4]);
```

Without a reference parameter, modifications to the array would not affect the caller's array.

An array passed by reference can also be replaced entirely.

```shl
fn clear_numbers(numbers: ref int[]) {
    numbers = [];
}

numbers := [1, 2, 3];

clear_numbers(ref numbers);

assert(array::is_empty(numbers));
```

## Forwarding references

A reference parameter can be passed by reference to another function.

```shl
fn increment(value: ref int) {
    value += 1;
}

fn increment_twice(value: ref int) {
    increment(ref value);
    increment(ref value);
}

number := 10;

increment_twice(ref number);

assert(number == 12);
```

Changes made through the forwarded reference affect the original variable.

## Native functions

Several native functions accept reference parameters.

For example, `array::sort()` modifies an existing array rather than returning a sorted copy.

```shl
numbers := [3, 1, 2];

array::sort(ref numbers);

assert(numbers == [1, 2, 3]);
```

The same reference syntax applies to both native and user-defined functions.

## When to use reference parameters

Reference parameters are useful when a function is intended to:

- Modify an existing variable.
- Manipulate an array in place.
- Update multiple variables belonging to the caller.

When a function simply calculates a new value, returning that value is often clearer.

```shl
fn square(value: int) -> int {
    return value * value;
}

number := 5;
result := square(number);
```

Use reference parameters when modifying the caller's variable is an intended part of the function's behaviour.
