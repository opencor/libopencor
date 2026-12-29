# Rules

- Never assume anything: if not sure, check (e.g. in the code, CI workflows, or Git history) before stating or relying on it.
- Never make one huge change: start with a list of steps, each small enough for someone to review and commit, then do one step at a time, stopping after each one so that they can do so.
- Never commit or push anything. Instead, at the end of each step, provide a short commit message in a code block, based on what is actually uncommitted (check `git status` and `git diff`). It is one sentence, prefixed with the area (e.g. `File: ...`, `SED document: ...`, `JavaScript: ...`, `Python: ...`, `Tests: ...`). If what is uncommitted covers several steps, say which files go with which message.
- Never edit `prebuilt` or generated code (`build`). In `extern` and `src/3rdparty`, only edit our own files (e.g. `CMakeLists.txt` and `README.md`), not upstream code, unless asked to (e.g. to upgrade a library).
- When upgrading libcurl, also update Mozilla's list of trusted certificate authorities (see `src/3rdparty/cacert/README.md`).
- When adding, upgrading, or removing a third-party library that we ship (i.e. not one that we only use to build or test libOpenCOR, e.g. GoogleTest and modp_b64), also update `NOTICE.txt` (its licence and that of any code bundled in it, copied verbatim from its source code). If codespell complains about a licence, add the line to `.codespellexclude` rather than alter it.
- Only change the version (`VERSION.txt`, i.e. `X.YYYYMMDD.Z`) with `./newversion`, never by hand.

# Building and testing

To build and test from scratch the C++ API, and the Python and JavaScript bindings:

```sh
./clean && cmake -G Ninja -S . -B build -DSHARED_LIBS=OFF -DPYTHON_BINDINGS=ON -DJAVASCRIPT_BINDINGS=ON && cmake --build build --target unit_testing && cmake --build build --target python_unit_testing && cmake --build build --target javascript_unit_testing
```

After changes that do not require CMake to be reconfigured, only build the relevant target(s): `unit_testing` (C++), `python_unit_testing` (Python), and/or `javascript_unit_testing` (JavaScript).

To run only some tests, run `ninja` from the `build` directory and then, still from there:

```sh
# C++: a test program (as listed by `ctest -N`), or some of its tests (the filter is <test suite>.<test name> and must
# match it all, so use wildcards to match part of it).
ctest -V -R api_file_tests
tests/api_file_tests --gtest_filter=BasicFileTest.localFile

# Python: a test file, optionally filtered (-k matches part of a test name).
cd tests/bindings/python && PYTHONPATH=. pytest -v test_file_basic.py -k test_local_file

# JavaScript: a test file, optionally filtered (--test-name-pattern matches part of a test name).
cd tests/bindings/javascript && node --test --test-name-pattern="Local file" file.basic.test.js
```

# Before calling something done

1. Review the changes: the code must be rock solid, the comments must be accurate, and there must be no regressions.
2. Format the code and check the spelling:

   ```sh
   ninja -C build format_code python_format_code javascript_format_code
   codespell --check-filenames --skip="./build,./extern,./prebuilt,*.patch,*.pem" --exclude-file=.codespellexclude
   ```

3. Build and test from scratch (see above).
4. Run the following checks, each of which needs its own configuration (as in CI):

   ```sh
   # Code analysis: no warnings.
   ./clean && cmake -G Ninja -S . -B build -DBUILD_TYPE=Release -DCODE_ANALYSIS=ON -DSHARED_LIBS=OFF && cmake --build build --target unit_testing

   # Code coverage: 100% for regions, functions, lines, and branches (needs LLVM's Clang, e.g.
   # CC=/opt/homebrew/opt/llvm/bin/clang CXX=/opt/homebrew/opt/llvm/bin/clang++).
   ./clean && cmake -G Ninja -S . -B build -DBUILD_TYPE=Release -DCODE_COVERAGE=ON -DSHARED_LIBS=ON && cmake --build build --target code_coverage

   # Memory checks: no leaks.
   ./clean && cmake -G Ninja -S . -B build -DBUILD_TYPE=Debug -DMEMORY_CHECKS=ON -DSHARED_LIBS=ON && cmake --build build --target memory_checks

   # Documentation: no warnings.
   ./clean && cmake -G Ninja -S . -B build -DDOCUMENTATION=ON && cmake --build build --target documentation
   ```

5. Build and test from scratch again, so that `build` is back to its usual configuration.
6. If something could not be checked (e.g. on Windows or Linux), say so.

# Code reviews

These rules apply to any code review, including `/code-review`. Only report a finding if it meets both of these criteria:

1. It has a good chance of happening to real users, i.e. through normal use of the API. Being able to reproduce it is not enough, so leave out anything that needs contrived or unusual input, or the API to be misused (e.g. passing an argument of the wrong type).
2. It is critical (i.e. a crash, a hang, data loss or corruption, a security issue, or wrong results without any error) and/or a regression (i.e. something that works in `main`, but not anymore). To call something a regression, check how `main` behaves.

Number the findings, so that they can be referred to (e.g. "address finding 1"). For each of them, say how likely it is and whether it is critical and/or a regression. If nothing meets both criteria, say so rather than report lesser findings.

# API changes

When adding to or changing the C++ API (`src/api/libopencor`):

- Update the Python bindings (`src/bindings/python`) and the JavaScript bindings (`src/bindings/javascript`) to match. Add any new class to `src/bindings/python/libopencor/__init__.py`.
- Document every public class, method, and enum with a Doxygen comment (`@brief`, etc.), like the existing headers.
- Add or update the tests in all three languages (see below).

# Tests

- Every C++ test in `tests/api` has a Python counterpart in `tests/bindings/python` and a JavaScript counterpart in `tests/bindings/javascript`. The three have the same names, order, and structure, and build expected values inline in the same way. They differ only where the language requires it.
- When a test cannot exist in JavaScript, the C++ test says why in a note (e.g. `// Note: this has no JavaScript equivalent since ...`).
- The JavaScript bindings never retrieve a file's contents, so JavaScript tests call `file.setContents(utils.fileContents(file.path))` where C++ and Python do not.
- Keep ruff's line splits in Python rather than restructuring a test to avoid them.

# Code conventions

## General

- New files start with the Apache 2.0 licence header used in existing files. New source files are registered in `src/CMakeLists.txt`, and new C++ test files in their folder's `tests.cmake`.
- Use British English (spelling and punctuation, e.g. no comma after "i.e." or "e.g.") in identifiers and text. Names imposed by, or made to match, external tools and libraries (e.g. `ModFlagBehavior` or `LLVM_ENABLE_SLP_VECTORIZER`) keep their American spelling.
- Use the Oxford comma (e.g. "Windows, Linux, and macOS").
- Text-based files (anywhere in the codebase, except patches and third-party files) have no trailing spaces and end with a newline.

## C++

- Always use curly brackets with control statements (e.g. `if` and `for`), with the body on its own line.
- Use `++i` and `--i` rather than `i++` and `i--`, unless the previous value is needed.
- Each public class `Foo` (`src/api/libopencor/foo.h`) has a private `Foo::Impl` class (`src/<area>/foo_p.h`). Its objects are created through a static `create()` method and handled through smart pointers (`FooPtr`), and copy and move are deleted.
- Use brace initialisation (e.g. `auto x {...};`), including for lambdas (e.g. `auto f {[](...) {...}};`) and loop variables (e.g. `for (size_t i {0}; ...)`).
- Prefix parameters with `p` (e.g. `pDocument`), including those of lambdas, and class members with `m` (e.g. `mFile`). The fields of a plain struct have no prefix (e.g. `FileLocation::fileName`).

## Constants and variables (all three languages)

- A constant is a variable initialised only from literals, enum values, other constants, and pure operations on them. Its name is in UPPER_SNAKE_CASE.
- A group is a run of consecutive declarations in the same block, separated only by empty lines or comments attached to a declaration. Any other code ends a group.
- Within a group, declare constants first, then leave an empty line, then declare the other variables. Never move a declaration out of its group, and leave a constant where it is if it depends on a variable of its group.
- Leave an empty line between declarations and the code that follows them.
- In JavaScript, `const loc = await libOpenCOR();` always comes first, before any module-level constant.

## Comments (all three languages)

- Fill comments to as close to 120 columns as possible.
- Leave an empty line between a comment and the code to which it applies. This does not apply to a comment at the end of a line of code.
- Use `Note:` for a single note, and `Note #1:`, `Note #2:`, etc. when there is more than one. Align continuation lines under the text that follows the label.
- Do not reflow preformatted comments, such as equation layouts.
