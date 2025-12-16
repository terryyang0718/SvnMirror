# svnMirror

`svnMirror` is a lightweight C++ utility that **automatically mirrors a local SVN working copy with its remote repository**, keeping directory structures in sync by adding and removing paths as needed.

It is designed for environments where **the local filesystem is the source of truth**, and the SVN repository must reflect it exactly.

---

## Features

- 🔄 Two-way structure synchronization between local and remote SVN
- ➕ Automatically adds missing directories to SVN
- ➖ Removes remote SVN paths that no longer exist locally
- 🌲 Recursively mirrors directory trees
- 🔗 Safely skips symbolic links
- ⚡ Uses standard SVN CLI commands (`svn ls`, `svn add`, `svn rm`, `svn ci`, `svn up`)
- 🧰 No external dependencies beyond SVN and standard C++ libraries

---

## How It Works

`svnMirror` performs two main passes:

1. **Local → Remote**
   - Traverses the local working copy
   - Adds directories that exist locally but not in the SVN repository
   - Commits additions automatically

2. **Remote → Local**
   - Traverses the SVN repository
   - Removes directories that no longer exist locally
   - Commits removals automatically

Finally, it updates the working copy to ensure consistency.

---

## Requirements

- Subversion (SVN) installed and available in `PATH`
- A valid SVN working copy
- C++ compiler (GCC or Clang)
- POSIX-compatible system (Linux / macOS)

> ⚠️ Windows is not supported (uses `unistd.h` and `dirent.h`).

---

## Build

```bash
g++ -std=c++11 -O2 svnMirror.cpp -o svnMirror
