
#include <gtest/gtest.h>

#include <shl/issues.hpp>
#include <shl/parser.hpp>
#include <shl/semantics.hpp>


TEST(Semantics, Ok)
{
  {
    Parser parser;
    auto script = parser.parse(std::string_view{});

    Semantics sem;
    sem.process(script);
    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      fn hello() {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      fn hello() {}

      hello();
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }
}

TEST(Semantics, VarUndeclared)
{
  {
    const std::string_view src = R"(
      a = 5;
      a: int;
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableUnknown), 1);
  }

  {
    const std::string_view src = R"(
      fn hello()
      {
        a = 5;
      }

      a: int;
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableUnknown), 1);
  }
}


TEST(Semantics, FuncDef)
{
  {
    const std::string_view src = R"(
      fn hello(a: bacon) {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnknownParamType), 1);
  }

  {
    // ErrorCode::UnknownParamType count is 1 because semantics skip when
    // when the first error is found on the function def
    const std::string_view src = R"(
      fn hello(a: bacon, b: cheese) {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnknownParamType), 1);
  }

  // return type
  {
    const std::string_view src = R"(
      fn hello(a: int) -> bacon {}
      fn hello2(a: int) -> cheese {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnknownReturnType), 2);
  }

  {
    const std::string_view src = R"(
      fn hello(a: int) {}
      fn hello(a: int) {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionDuplicate), 1);
  }

  // overloading not permitted yet
  {
    const std::string_view src = R"(
      fn hello(a: int) {}
      fn hello(b: str) {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionDuplicate), 1);
  }
}


TEST(Semantics, FuncCall)
{
  {
    const std::string_view src = R"(
      fn hello(a: int) {}

      hello();
      hello(1,2,3);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallArgsCount), 2);
  }

  {
    const std::string_view src = R"(
      fn hello(a: int) {}

      hello("str");
      hello(true);
      hello(1.5);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallArgType), 3);
  }

  {
    const std::string_view src = R"(
      fn scalar(a: int) {}
      fn array(a: int[]) {}

      scalar(1);
      array([1,2]);

      scalar([1,2]);
      array(1);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallArgType), 2);
  }

  {
    const std::string_view src = R"(
      fn scalar_ref(a: ref int) {}
      fn array_ref(a: ref int[]) {}

      i :int;
      ints := [1,2];
      strs := ["a", "b"];

      scalar_ref(ref i);
      array_ref(ref ints);

      scalar_ref(i);          # no 'ref'
      array_ref(ref strs);    # 'ref' but wrong type

    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_EQ(script.issues->get_error_count(), 2);
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallArgType), 1);
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallRefRequired), 1);
  }

  {
    const std::string_view src = R"(
      fn get_scalar() -> int {
          return 1;
      }

      fn get_array() -> int[] {
          return [1,2];
      }

      fn array(a: int[]) {}
      fn scalar(a: int) {}

      array(get_array());
      scalar(get_scalar());

      scalar(get_array());
      array(get_scalar());
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_EQ(script.issues->get_error_count(), 2);
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallArgType), 2);
  }
}


TEST(Semantics, FuncCall_RefInvalid)
{
  {
    const std::string_view src = R"(
      fn hello(x: ref int) {}

      a: int;
      hello(a);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallRefRequired), 1);
  }

  {
    const std::string_view src = R"(
      fn hello(x: int) {}

      a: int;
      hello(ref a);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallParamNotRef), 1);
  }

  {
    const std::string_view src = R"(
      fn hello(x: ref int) {}

      hello(ref 42);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionCallParamRefTypeInvalid), 1);
  }
}


TEST(Semantics, FuncDef_ReturnValid)
{
  {
    const std::string_view src = R"(
      fn foo1() -> str[]
      {
        return ["a", "b"];
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      fn foo1() -> int[]
      {
        return [1,2,3];
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }
}


TEST(Semantics, FuncDef_ReturnInvalid)
{
  {
    const std::string_view src = R"(
      fn foo1() -> int {}
      fn foo2() {}
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnExprExpected), 1);
  }

  {
    const std::string_view src = R"(
      fn foo1() -> int { return "one"; }
      fn foo2() { return "one"; }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnExpression), 2);
  }

  {
    const std::string_view src = R"(
      fn foo1() -> str[]
      {
        return "a";
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnExpression), 1);
  }

  {
    const std::string_view src = R"(
      fn foo1() -> str[]
      {
        return [1,2];
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnExpression), 1);
  }

  {
    const std::string_view src = R"(
      fn bad3() -> str
      {
          return ["hello"];
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnExpression), 1);
  }

  {
    const std::string_view src = R"(
      fn bad4() -> void[]
      {
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnVoidArray), 1);
  }
}

TEST(Semantics, FuncDef_ReturnPaths_Ok)
{
  {
    const std::string_view src = R"(
      fn foo0(a: int) -> int
      {
        return 1;
      }

      fn foo1(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }

        return 42;
      }

      fn foo2(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else {
          return 42;
        }
      }

      fn foo3(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 1) {
          return 1;
        }
        else {
          return 42;
        }
      }

      fn foo4(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 1) {
          return 1;
        }
        else if (a == 2) {
          return 2;
        }
        else {
          return 42;
        }
      }

      fn foo5(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 1) {
          return 1;
        }
        else if (a == 2) {
          return 2;
        }

        return 42;
      }

      fn foo6(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 2) {
          return 2;
        }
        else {

        }

        if (a == 3) {
          return 3;
        }

        return 42;
      }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_FALSE(script.issues->have_warnings());
  }
}

TEST(Semantics, FuncDef_ReturnPaths_Fail)
{
  {
    const std::string_view src = R"(
      fn foo(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_TRUE(script.issues->have_warnings());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnPaths), 1);
  }

  {
    const std::string_view src = R"(
      fn foo(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else {

        }
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_TRUE(script.issues->have_warnings());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnPaths), 1);
  }

  {
    const std::string_view src = R"(
      fn foo(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 1) {

        }
        else {
          return 42;
        }
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_TRUE(script.issues->have_warnings());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnPaths), 1);
  }

  {
    const std::string_view src = R"(
      fn foo(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 1) {
          return 1;
        }
        else if (a == 2) {
          return 2;
        }
        else {

        }
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_TRUE(script.issues->have_warnings());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnPaths), 1);
  }

  {
    const std::string_view src = R"(
      fn foo(a: int) -> int
      {
        if (a == 0) {
          return 0;
        }
        else if (a == 2) {
          return 2;
        }
        else {

        }

        if (a == 3) {
          return 3;
        }
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_TRUE(script.issues->have_warnings());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnPaths), 1);
  }

  {
    // this is not actually a problem, but the analyser doesn't do full control flow analysis
    const std::string_view src = R"(
      fn foo(a: int) -> int
      {
        if (true) {
          return 42;
        }
      }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
    ASSERT_TRUE(script.issues->have_warnings());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionReturnPaths), 1);
  }
}


TEST(Semantics, VariableDecl_UnknownType)
{
  {
    const std::string_view src = R"(
      a: int;
      b: bacon;
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnknownVarType), 1);
  }

  {
    const std::string_view src = R"(
      a: int;
      b: bacon;

      fn foo()
      {
        c: cheese;
      }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnknownVarType), 2);
  }
}

TEST(Semantics, VariableDecl_InitVoid)
{
  const std::string_view src = R"(
    fn foo() {}
    a := foo();
  )";

  Parser parser;
  auto script = parser.parse(src);

  Semantics sem;
  sem.process(script);

  ASSERT_TRUE(script.issues->have_errors());
  ASSERT_EQ(script.issues->get_count(ErrorCode::VariableInitVoid), 1);
}


TEST(Semantics, VariableDecl_Valid)
{
  {
    const std::string_view src = R"(
      fn foo() -> int { return 1; }
      a := foo();
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      fn foo1(a: int) -> int { return 1; }

      a: int;
      foo1(a);
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }
}


TEST(Semantics, VariableDecl_ArrayValid)
{
  {
    const std::string_view src = R"(
      a := ["a", "b", "c"];
      b := ["hello", get_value()];
      c := ["hello", a[0]];

      println(a[0]);
      println(b[0], b[get_index()]);

      fn get_value() -> str { return "world"; }
      fn get_index() -> int { return 1; }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      a := [1,2,3];
      b := [1,2,3];
      c := a[0] + b[0];
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }
}

TEST(Semantics, VariableDecl_ArrayInvalid)
{
  {
    const std::string_view src = R"(
      a := ["a", "b", "c"];
      b := [["a"]];       # nested arrays not permitted
      c := ["x", 1];      # item types differ
      d := [1, "x"];      # item types differ
      e := ["c", ["x"]];  # nested array from literal
      f := [a, "c"];      # nested array from variable
      g := [foo()];       # foo() does not exist
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::ArrayItemTypeMismatch), 2);
    ASSERT_EQ(script.issues->get_count(ErrorCode::ArrayItemType), 3);
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionNotExist), 1);
  }

  {
    const std::string_view src = R"(
      a := [];
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::ArrayCannotInferType), 1);
  }

  {
    const std::string_view src = R"(
      a := [1,2,3];

      println(a["zero"]);
      println(a[foo()]);

      fn foo() -> bool { return false; }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::ArrayIndexNotInt), 2);
  }

  {
    const std::string_view src = R"(
      a := [1,2,3];
      b := ["a"];
      c := a[0] + b[0];
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::BinaryOperandsInvalid), 1);
  }
}


TEST(Semantics, Condition)
{
  {
    const std::string_view src = R"(
      a: int;
      b: int;

      if (a > b)
      {
      }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      a: int;
      b: int;

      if (a)
      {
      }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::ConditionNotBool), 1);
  }

  {
    const std::string_view src = R"(
      a: int;
      b: int;

      if (a > b)
      {
        foo();
      }
    )";

    Parser parser;
    auto script = parser.parse(src);

    Semantics sem;
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionNotExist), 1);
  }
}


TEST(Semantics, VarAssign)
{
  {
    const std::string_view src = R"(
      a: int;
      a = 5;
      a = "asda";
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableAssignType), 1);
  }

  {
    const std::string_view src = R"(
      fn foo() {}

      a: int;
      a = foo();
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableAssignType), 1);
  }

  {
    const std::string_view src = R"(
      a :int;
      a += 1;
      a -= 1;

      b :str;
      b += "";

      c :dec;
      c += 1.5;
      c -= 1.5;
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      a: str;
      a -= "sda";   # cannot subtract a string
      a += ["sda"]; # array not allowed

      b: bool;
      b += true; # cannot add bool

      c := [1,2];
      c += [3,4]; # array not allowed
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_EQ(script.issues->get_error_count(), 4);
    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableAssignOpType), 3);
    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableAssignType), 1);
  }

  {
    const std::string_view src = R"(
      fn get_scalar() -> int {
        return 1;
      }

      fn get_array() -> int[] {
        return [1,2];
      }

      i := get_scalar();
      ints := get_array();

      i = get_array();      # array to scalar
      ints = get_scalar();  # scalar to array

      ints[0] = "a";
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_EQ(script.issues->get_error_count(), 3);
    ASSERT_EQ(script.issues->get_count(ErrorCode::VariableAssignType), 3);
  }
}


TEST(Semantics, ParenthesisErrors)
{
  const std::string_view src = R"(
    a := (1+true);
    b := (1+foo());

    fn foo2() -> int {}

    c :int;
    c = (1+2) + (foo2()+true);
  )";

  Parser parser;
  Semantics sem;

  auto script = parser.parse(src);
  sem.process(script);

  ASSERT_TRUE(script.issues->have_errors());
  ASSERT_EQ(script.issues->get_count(ErrorCode::BinaryOperandsInvalid), 2);
  ASSERT_EQ(script.issues->get_count(ErrorCode::FunctionNotExist), 1);
}


TEST(Semantics, Parenthesis)
{
  const std::string_view src = R"(
    fn foo1() -> int { return 0; }
    fn foo2() -> str { return ""; }
    fn foo3(x: str) -> int { return 0; }

    a := (1 + 2);
    b := (1 + foo1()) + foo3("");

    c :int;
    c = (foo1()+1) + foo3(foo2());
  )";

  Parser parser;
  Semantics sem;

  auto script = parser.parse(src);
  sem.process(script);

  ASSERT_FALSE(script.issues->have_errors());
}


TEST(Semantics, UnaryExpressions)
{
  {
    const std::string_view src = R"(
      a := !3;
      b := ~true;
      c := ~1.5;
      d := -false;
      e := !(4);
      f := !foo();

      fn foo() {}
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnaryOperandInvalid), 5);
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnaryOperandVoid), 1);
  }

  {
    const std::string_view src = R"(
      fn foo() -> int { return 1; }
      fn foo_void() { }

      a := 0;
      ++(a + 1);
      ++foo();
      ++foo_void();
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnaryOperandInvalid), 2);
    ASSERT_EQ(script.issues->get_count(ErrorCode::UnaryOperandVoid), 1);
  }
}


TEST(Semantics, DivideByZeroLiteral)
{
  const std::string_view src = R"(
    a := 1/0;
  )";

  Parser parser;
  Semantics sem;

  auto script = parser.parse(src);
  sem.process(script);

  ASSERT_TRUE(script.issues->have_errors());
  ASSERT_EQ(script.issues->get_count(ErrorCode::ExprDivideByZero), 1);
}


TEST(Semantics, OutOfRange)
{
  const std::string_view src = R"(
    a := -9223372036854775808;
    b := 9223372036854775808;
  )";

  Parser parser;
  Semantics sem;

  auto script = parser.parse(src);
  sem.process(script);

  ASSERT_TRUE(script.issues->have_errors());
  ASSERT_EQ(script.issues->get_count(ErrorCode::OutOfRange), 2);
}

TEST(Semantics, LoopWhile_Valid)
{
  const std::string_view src = R"(
    i :int;

    while (i < 5) {}
    while (i < foo()) {}
    while (foo() < i) {}

    fn foo() -> int { return 0; }
  )";

  Parser parser;
  Semantics sem;

  auto script = parser.parse(src);
  sem.process(script);

  ASSERT_FALSE(script.issues->have_errors());
}

TEST(Semantics, LoopWhile_Invalid)
{
  const std::string_view src = R"(
    i :int;

    while (i) {}
    while (foo_int()) {}
    while (foo_void()) {}
    while (5.5) {}

    fn foo_int() -> int {}
    fn foo_void() {}
  )";

  Parser parser;
  Semantics sem;

  auto script = parser.parse(src);
  sem.process(script);

  ASSERT_TRUE(script.issues->have_errors());
  ASSERT_EQ(script.issues->get_count(ErrorCode::ConditionNotBool), 4);
}

TEST(Semantics, LogicalOperators)
{
  {
    const std::string_view src = R"(
      a := true;
      b := false;
      c := a && b;

      while (c) {}
      while (a || b){ a = false; }
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_FALSE(script.issues->have_errors());
  }

  {
    const std::string_view src = R"(
      a := true;
      b := a && 2;
      c := a || "true";
    )";

    Parser parser;
    Semantics sem;

    auto script = parser.parse(src);
    sem.process(script);

    ASSERT_TRUE(script.issues->have_errors());
    ASSERT_EQ(script.issues->get_count(ErrorCode::BinaryOperandsInvalid), 2);
  }
}


TEST(Semantics, StringLiteral_Escapes)
{
  ASSERT_TRUE(valid_string_escapes(R"(hello\nworld)"));
  ASSERT_TRUE(valid_string_escapes(R"(hello\tworld)"));
  ASSERT_TRUE(valid_string_escapes(R"(hello\\world)"));
  ASSERT_TRUE(valid_string_escapes(R"(hello\"world)"));

  ASSERT_FALSE(valid_string_escapes(R"(hello\qworld)"));
  ASSERT_FALSE(valid_string_escapes("hello\\"));
}
