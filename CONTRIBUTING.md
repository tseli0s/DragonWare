## Contributing to DragonWare
This document describes how to contribute to DragonWare, rules you must follow and links to resources you may need as a contributor.

DragonWare is fully free software, licensed under the GPLv3. This means that all contributions will only be accepted under the same license, which is assumed unless otherwise stated.

## 1. Creating merge requests:
DragonWare uses `git` as it VCS. Although you are expected to know how to use it, here are some simple instructions on creating a pull request from a local copy of the repository:
1. Fork this repository, and make sure it's public so CI can run.
2. Clone the forked repository locally (You won't need to do this more than once; Work on each feature / bug fix from the repository without duplicating it):
```sh
$ git clone https://github.com/<YOUR USERNAME>/DragonWare.git && cd DragonWare/
```
3. For your new code, do **NOT** commit to the master branch. Instead, create and switch to a new branch, named after what you are planning to contribute:
```sh
$ git fetch upstream
$ git checkout -b new-feature upstream/master
# Here you need to commit your changes.
$ git add src/some-file.c && git commit -s
$ git push -u origin new-feature
```
### 1.1. Commit Signoffs and Acknowledgement
All commits *must* be signed off. `git` does this automatically by using the `-s` flag during `git commit`. Any commit that hasn't been signed off cannot be merged.

### 1.2. Licensing
You can only use code from other projects that is compatible with DragonWare's license and respect those project's licenses as they require you to. Your code must also be provided under the same license as DragonWare to avoid licensing conflicts in the tree.

## 2. Commit Messages
DragonWare uses a simple naming scheme for git commits: Part of the codebase and subsystem or subpart of it. In some cases, the function name is used at times, but this is a special case that you shouldn't worry for now.
```sh
# Example: Committing a change that added the intmax_t typedef in stddef.h in libc
$ git commit -s -m "libc: stddef: Add `intmax_t` definition." -m "Add the intmax_t typedef in stddef.h as required by the C standard."
```

*Also, good habit to have: Explain why this change was made in the commit message body, if it fixes some regression/bug/warning, in general, add a few more details to make bisecting and inspecting easier for everybody.*

# Coding Style
DragonWare has a [.clang-format](./.clang-format) file, such that most of the bulk of keeping a consistent style is already taken care of. Make sure to use the [`tools/format-all.sh`](./tools/format-all.sh) script to format everything en masse. Alternatively, use an auto formatting tool in combination with your editor or just format every file right before committing it. Just try to keep it formatted.

As far as naming stuff goes:
- `PascalCase` for types, *some* macros (only a few of them) and functions.
- `snake_case` (preferably omit the underscore but doesn't matter much) for variables and function parameters.
- `SCREAMING_CASE` for almost all macros and constants throughout the code. This also includes the C23 `constexpr` variables.

In general, function names should be descriptive (please don't write something like `wcsnrtombs()` and expect me to merge it) and variable names should be short but still readable for somebody that doesn't understand what's going on.

Here's a simple code example that shows this style in practice, with some comments to pinpoint the important parts:

```c
/* macros and constants use screaming case */
#define BUFFER_SIZE 100

/* also note how the backslashes are all aligned on the
 * same column */
#define RUN_FOR_EACH(arr, __LAMBDA__) do {          \
        for (int i = 0; i < arraysize(obj); i++) { \
            typeof(*arr) this = arr[i];            \
            __LAMBDA__                             \
        }                                          \
    } while (0)

/* PascalCase for the function name, clear explicit name
 * that does tell you it'll count elements of something,
 * parameter name uses lowercase
 */
static inline Size CountElements(int *arr[]) {
    Size i = 0;

    /* generally we skip the brackets if possible,
     * unless there's a good reason not to */
    while (arr[i] != nullptr)
        i++;
    return i;
}

int main(int argc, char **argv) {
    /* once again lowercase snake case names */
    int a = 1, b = 16, c = 14;
    int *arr[] = { &a, &b, &c, nullptr };
    size_t nelems = CountElements(arr);

    printf("amount of elements: %zu", nelems);
    RUN_FOR_EACH(arr, {
        printf("int: %d\n", this);
        fflush(stdout);
    })
    return 0;
}
```
