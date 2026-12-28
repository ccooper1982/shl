# Array Functions

The `array::` namespace provides functions for inspecting, modifying, searching and sorting arrays.

Arrays contain elements of a single type. Functions accepting additional values or arrays require those values to match the element type of the original array.

Functions that modify an array require it to be passed by reference using the `ref` keyword.

In the function signatures on this page, `T` represents the element type of an array.

See [Arrays](../language/arrays.md) and [Reference Parameters](../language/references.md) for further information.

## Function overview

| Function | Description | Modifies array |
| --- | --- | --- |
| [`array::append()`](#arrayappend) | Appends values to an array. | Yes |
| [`array::remove()`](#arrayremove) | Removes all occurrences of specified values. | Yes |
| [`array::remove_at()`](#arrayremove_at) | Removes elements at a specified index. | Yes |
| [`array::sort()`](#arraysort) | Sorts an array in place. | Yes |
| [`array::size()`](#arraysize) | Obtains the number of elements. | No |
| [`array::is_empty()`](#arrayis_empty) | Determines whether an array is empty. | No |
| [`array::contains()`](#arraycontains) | Determines whether all specified values are present. | No |
| [`array::intersect()`](#arrayintersect) | Obtains the unique elements common to two arrays. | No |

## array::append()

```text
array::append(dest: ref T[], values: (T | T[])...) -> int
```

Appends one or more values to the end of an array.

Each additional argument may be an individual value or an array containing values of the same element type as the destination array.

When an array is supplied, its individual elements are appended rather than the array itself.

**Parameters**

| Parameter | Description |
| --- | --- |
| `dest` | The destination array, passed by reference. |
| `values` | One or more individual values or arrays to append. |

**Return value**

The number of elements in the destination array after the operation.

**Behaviour**

- Existing elements are preserved.
- New elements are appended in the order in which they are supplied.
- Duplicate values are permitted.
- Appending an empty array has no effect.
- An array may be appended to itself.

**Error behaviour**

Arguments whose element types do not match the destination array are rejected during semantic analysis.

**Examples**

Appending individual values:

```shl
numbers := [1, 2, 3];

size := array::append(ref numbers, 4, 5);

assert(numbers == [1, 2, 3, 4, 5]);
assert(size == 5);
```

Appending another array:

```shl
numbers := [1, 2];
additional := [3, 4];

array::append(ref numbers, additional);

assert(numbers == [1, 2, 3, 4]);
assert(additional == [3, 4]);
```

Combining individual values and arrays:

```shl
names := ["Alice"];

array::append(ref names, "Bob", ["Charlie", "David"], "Eve");

assert(names == ["Alice", "Bob", "Charlie", "David", "Eve"]);
```

Appending to an empty array:

```shl
numbers: int[];

assert(array::append(ref numbers, 10, 20) == 2);
assert(numbers == [10, 20]);
```

Appending an array to itself:

```shl
numbers := [1, 2, 3];

array::append(ref numbers, numbers);

assert(numbers == [1, 2, 3, 1, 2, 3]);
```

!!! note
    `array::append()` returns the resulting array size, not the number of elements appended.

## array::remove()

```text
array::remove(array: ref T[], values: (T | T[])...) -> int
```

Removes all occurrences of one or more specified values from an array.

Each additional argument may be an individual value or an array of values to remove.

**Parameters**

| Parameter | Description |
| --- | --- |
| `array` | The array to modify, passed by reference. |
| `values` | One or more individual values or arrays identifying the elements to remove. |

**Return value**

The number of elements remaining in the array after the operation.

**Behaviour**

- All occurrences of each specified value are removed.
- The relative order of remaining elements is preserved.
- Values that are not present in the array are ignored.
- Removing an empty array has no effect.
- Supplying the destination array itself as a removal argument removes all its elements.

**Error behaviour**

Arguments whose element types do not match the destination array are rejected during semantic analysis.

**Examples**

Removing a single value:

```shl
numbers := [1, 2, 3, 2, 4];

size := array::remove(ref numbers, 2);

assert(numbers == [1, 3, 4]);
assert(size == 3);
```

Removing multiple values:

```shl
numbers := [1, 2, 3, 4, 5, 2];

array::remove(ref numbers, 2, 4);

assert(numbers == [1, 3, 5]);
```

Combining individual values and arrays:

```shl
names := ["Alice", "Bob", "Charlie", "Bob", "David"];

array::remove(ref names, "Bob", ["Charlie", "David"]);

assert(names == ["Alice"]);
```

Removing a value that does not exist:

```shl
numbers := [1, 2, 3];

assert(array::remove(ref numbers, 99) == 3);
assert(numbers == [1, 2, 3]);
```

Removing all elements:

```shl
numbers := [1, 2, 3];

assert(array::remove(ref numbers, numbers) == 0);
assert(array::is_empty(numbers));
```

!!! tip
    An array can also be cleared directly by assigning an empty array to it.

    ```shl
    numbers := [1, 2, 3];
    numbers = [];

    assert(array::is_empty(numbers));
    ```

!!! note
    `array::remove()` removes every occurrence of a value. To remove a particular element by its position, use `array::remove_at()`.

## array::remove_at()

```text
array::remove_at(array: ref T[], index: int, count: int = 1) -> int
```

Removes one or more consecutive elements from an array, starting at a specified index.

**Parameters**

| Parameter | Description |
| --- | --- |
| `array` | The array to modify, passed by reference. |
| `index` | The index of the first element to remove. Negative indices are relative to the end of the array. |
| `count` | The number of elements to remove. Defaults to `1`. |

**Return value**

The number of elements remaining in the array after the operation.

**Indexing**

Array indices are zero-based.

Negative indices identify elements relative to the end of the array.

For an array containing five elements:

| Index | Element |
| --- | --- |
| `0` or `-5` | First element |
| `1` or `-4` | Second element |
| `2` or `-3` | Third element |
| `3` or `-2` | Fourth element |
| `4` or `-1` | Last element |

**Behaviour**

- Removal begins at the specified index.
- Remaining elements retain their relative order.
- If the removal count exceeds the number of elements available from the specified index, all remaining elements from that index are removed.
- A removal count of zero leaves the array unchanged, provided the index is valid.

**Error behaviour**

A runtime error occurs if:

- The index is outside the valid array bounds.
- The array is empty.
- The removal count is negative.

The index must be valid even when the removal count is zero.

**Examples**

Removing a single element:

```shl
numbers := [10, 20, 30, 40];

size := array::remove_at(ref numbers, 1);

assert(numbers == [10, 30, 40]);
assert(size == 3);
```

Removing multiple consecutive elements:

```shl
numbers := [10, 20, 30, 40, 50];

array::remove_at(ref numbers, 1, 3);

assert(numbers == [10, 50]);
```

Removing the last element:

```shl
numbers := [10, 20, 30];

array::remove_at(ref numbers, -1);

assert(numbers == [10, 20]);
```

Removing the last two elements:

```shl
numbers := [10, 20, 30, 40];

array::remove_at(ref numbers, -2, 2);

assert(numbers == [10, 20]);
```

Removing all elements from a specified position:

```shl
numbers := [1, 2, 3, 4, 5];

array::remove_at(ref numbers, 2, 100);

assert(numbers == [1, 2]);
```

Removing zero elements:

```shl
numbers := [1, 2, 3];

assert(array::remove_at(ref numbers, 0, 0) == 3);
assert(numbers == [1, 2, 3]);
```

!!! important
    Unlike `array::remove()`, this function removes elements according to their position rather than their value.

## array::sort()

```text
array::sort(array: ref T[], ascending: bool = true) -> void
```

Sorts the elements of an array in place.

By default, elements are sorted in ascending order.

**Parameters**

| Parameter | Description |
| --- | --- |
| `array` | The array to sort, passed by reference. |
| `ascending` | When `true`, sorts in ascending order. When `false`, sorts in descending order. Defaults to `true`. |

**Behaviour**

- The original array is modified.
- The number of elements remains unchanged.
- Duplicate values are preserved.
- Empty arrays and arrays containing a single element remain unchanged.
- Elements are ordered using the corresponding relational comparison operations.

**Return value**

This function does not return a value.

**Examples**

Sorting integers in ascending order:

```shl
numbers := [5, 2, 4, 1, 3];

array::sort(ref numbers);

assert(numbers == [1, 2, 3, 4, 5]);
```

Sorting integers in descending order:

```shl
numbers := [5, 2, 4, 1, 3];

array::sort(ref numbers, false);

assert(numbers == [5, 4, 3, 2, 1]);
```

Sorting decimal values:

```shl
numbers := [3.5, 1.5, 2.5];

array::sort(ref numbers);

assert(numbers == [1.5, 2.5, 3.5]);
```

Sorting strings:

```shl
names := ["Charlie", "Alice", "Bob"];

array::sort(ref names);

assert(names == ["Alice", "Bob", "Charlie"]);
```

Duplicate values are preserved:

```shl
numbers := [3, 1, 2, 1, 3];

array::sort(ref numbers);

assert(numbers == [1, 1, 2, 3, 3]);
```

Preserving the original array:

```shl
original := [3, 1, 2];
sorted := original;

array::sort(ref sorted);

assert(original == [3, 1, 2]);
assert(sorted == [1, 2, 3]);
```

!!! note
    `array::sort()` modifies the supplied array directly. To obtain a sorted array without modifying the original, copy the array before sorting it.

## array::size()

```text
array::size(array: T[]) -> int
```

Obtains the number of elements contained in an array.

**Parameters**

| Parameter | Description |
| --- | --- |
| `array` | The array to inspect. |

**Return value**

The number of elements in the array.

An empty array has a size of zero.

**Examples**

```shl
numbers := [10, 20, 30];

assert(array::size(numbers) == 3);
```

Obtaining the size of an empty array:

```shl
numbers: int[];

assert(array::size(numbers) == 0);
```

Iterating over an array using indices:

```shl
names := ["Alice", "Bob", "Charlie"];

index := 0;

while (index < array::size(names)) {
    println(index, ": ", names[index]);
    index += 1;
}
```

Output:

```text
0: Alice
1: Bob
2: Charlie
```

Obtaining the last element of a non-empty array:

```shl
numbers := [10, 20, 30];

assert(numbers[array::size(numbers) - 1] == 30);
```

Alternatively, negative indexing can be used to access the last element directly.

```shl
assert(numbers[-1] == 30);
```

## array::is_empty()

```text
array::is_empty(array: T[]) -> bool
```

Determines whether an array contains no elements.

**Parameters**

| Parameter | Description |
| --- | --- |
| `array` | The array to inspect. |

**Return value**

Returns `true` if the array contains no elements. Otherwise, returns `false`.

**Examples**

```shl
numbers: int[];

assert(array::is_empty(numbers));

array::append(ref numbers, 10);

assert(!array::is_empty(numbers));
```

Checking an array before accessing its first element:

```shl
fn first_or_default(numbers: int[], fallback: int) -> int
{
    return fallback if (array::is_empty(numbers));
    return numbers[0];
}

empty: int[];

assert(first_or_default(empty, 99) == 99);
assert(first_or_default([10, 20], 99) == 10);
```

!!! tip
    Use `array::is_empty()` when checking whether an array contains elements, rather than comparing its size with zero.

## array::contains()

```text
array::contains(array: T[], values: (T | T[])...) -> bool
```

Determines whether an array contains all specified values.

At least one additional argument must be supplied. Each additional argument may be an individual value or an array of values.

**Parameters**

| Parameter | Description |
| --- | --- |
| `array` | The array to search. |
| `values` | One or more individual values or arrays identifying the elements to search for. |

**Return value**

Returns `true` if every specified value is present in the array. Otherwise, returns `false`.

**Behaviour**

- Values are matched using equality comparison.
- Values do not need to appear in the order in which they are supplied.
- When an array is supplied as a search argument, each of its elements is checked independently.
- Repeated search values do not require multiple occurrences in the source array.
- An empty search array is considered to be contained in any array.

The original array is not modified.

**Error behaviour**

Search arguments whose element types do not match the source array are rejected during semantic analysis.

**Examples**

Searching for an individual value:

```shl
numbers := [1, 2, 3];

assert(array::contains(numbers, 2));
assert(!array::contains(numbers, 4));
```

Searching for multiple values:

```shl
numbers := [1, 2, 3, 4];

assert(array::contains(numbers, 1, 3));
assert(!array::contains(numbers, 1, 5));
```

Searching for the elements of another array:

```shl
numbers := [1, 2, 3, 4];

assert(array::contains(numbers, [2, 4]));
assert(!array::contains(numbers, [2, 5]));
```

Combining individual values and arrays:

```shl
numbers := [1, 2, 3, 4];

assert(array::contains(numbers, 1, [2, 3], 4));
```

Search order does not matter:

```shl
assert(array::contains([1, 2, 3], [3, 1]));
```

Repeated search values do not require repeated occurrences:

```shl
assert(array::contains([1, 2, 3], 2, 2));
assert(array::contains([1, 2, 3], [2, 2, 2]));
```

Searching for an empty array:

```shl
empty: int[];

assert(array::contains([1, 2, 3], empty));
assert(array::contains(empty, empty));
assert(!array::contains(empty, 1));
```

!!! note
    `array::contains()` checks whether all specified values are present. It does not search for a consecutive sequence of elements

## array::intersect()

Returns a new array containing the elements common to two arrays.

### Signature

```text
array::intersect(left: T[], right: T[]) -> T[]
```

### Parameters

| Parameter | Description |
|---|---|
| `left` | The first array. |
| `right` | The second array. |

Both arrays must have the same element type.

### Return value

A new array containing the elements present in both input arrays.

Duplicate elements are removed from the result, and the order of elements from the first array is preserved.

Neither input array is modified.

If the arrays have no common elements, or either array is empty, an empty array is returned.

### Examples

Finding common integers:

```shl
left := [1, 2, 3, 4, 5];
right := [3, 4, 5, 6, 7];

result := array::intersect(left, right);

println(result);
```

Output:

```text
[3, 4, 5]
```

Duplicate elements are removed, and the original order is preserved:

```shl
left := [5, 3, 5, 2, 3];
right := [2, 3, 5];

println(array::intersect(left, right));
```

Output:

```text
[5, 3, 2]
```

Finding common strings:

```shl
requested := ["git", "clang", "meson"];
available := ["meson", "git", "ninja"];

println(array::intersect(requested, available));
```

Output:

```text
[git, meson]
```

### Error behaviour

Passing arrays with different element types results in a semantic error.

### Notes

- The result contains unique elements.
- The result is not automatically sorted.
- The order of the arguments may affect the order of the returned elements.
- String comparisons are case-sensitive.
- Neither input array requires a reference parameter.

See also: [`array::contains()`](#arraycontains).
