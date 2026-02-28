# Adding a Diagnostic Test

## Step 1: Create a plugin

Create `tests/plugins/my_test.cpp`:

```cpp
class MyTest final : public diagcore::Test {
 public:
  std::string name() const override { return "my-test"; }
  std::string description() const override { return "Short description"; }
  diagcore::TestResult run() override {
    diagcore::TestResult result;
    result.name = name();
    result.status = diagcore::TestStatus::Pass;
    result.message = "ok";
    return result;
  }
};

REGISTER_DIAG_TEST(MyTest);
```

## Step 2: Wire into build

Add the plugin source to `add_executable(diaglabr ...)` in `CMakeLists.txt`.

## Step 3: Add to profile

Add `"my-test"` in the desired profile mapping in `cli/main.cpp`.

## Step 4: Verify

```bash
cmake --build build -j
./build/diaglabr list
./build/diaglabr run --only my-test
```
