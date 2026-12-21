# Design notes

## Modules

```mermaid
flowchart TD
    main[main.cpp: menu] --> fs[FileSystem]
    main --> cmp[compare.cpp]
    cmp --> fs
    fs --> dir[DirectoryManager]
    fs --> alloc[AllocationManager]
    fs --> disk[Disk]
    alloc --> bmp[Bitmap]
    fs --> bmp
```

## Data structures

| What            | Stored as                          |
|-----------------|------------------------------------|
| Disk blocks     | vector of 512-byte arrays          |
| Next pointers   | vector of int (linked allocation)  |
| Free space      | vector<bool> bitmap                |
| Files           | map: full path -> FileEntry        |
| Directories     | map: full path -> sub-directories  |

## Allocation methods

| Method     | How a file is found            | Good           | Bad                      |
|------------|--------------------------------|----------------|--------------------------|
| Contiguous | start block + length           | fast access    | external fragmentation   |
| Linked     | each block points to the next  | uses any block | slow direct access       |
| Indexed    | index block lists all blocks   | direct access  | one extra block per file |

## Writing a file

```mermaid
flowchart TD
    A[write request] --> B{file exists?}
    B -- no --> X[error]
    B -- yes --> C[mark old blocks free]
    C --> D{new blocks available?}
    D -- no --> E[take old blocks back, error]
    D -- yes --> F[write data and pointers or index]
```
