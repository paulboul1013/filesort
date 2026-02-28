# filesort

`filesort` is a small C command-line tool that organizes files in a target directory by file extension.

It scans one directory level, creates category folders when needed, and moves regular files into these folders:

- `Documents`
- `Images`
- `Videos`
- `Music`
- `Archives`
- `Others`

Unknown extensions and files without a matching rule are placed in `Others`.

## Features

- Case-insensitive extension matching
- `--dry-run` mode to preview changes
- Duplicate filename handling with `name(1).ext`, `name(2).ext`, ...
- Configurable conflict handling with `--conflict=rename|skip|overwrite`
- Ignores subdirectories while scanning

## Supported Mappings

| Extensions | Folder |
| --- | --- |
| `.txt`, `.pdf`, `.doc`, `.docx` | `Documents` |
| `.jpg`, `.png`, `.gif` | `Images` |
| `.mp4`, `.mkv` | `Videos` |
| `.mp3`, `.wav` | `Music` |
| `.zip`, `.tar`, `.gz` | `Archives` |
| anything else | `Others` |

## Build

```bash
make build
```

Strict build:

```bash
make strict
```

## Usage

Organize the current directory:

```bash
./filesort
```

Organize a specific directory:

```bash
./filesort /path/to/target
```

Preview changes without moving files:

```bash
./filesort /path/to/target --dry-run
```

Skip files when the destination already exists:

```bash
./filesort /path/to/target --conflict=skip
```

Overwrite existing files in the destination folder:

```bash
./filesort /path/to/target --conflict=overwrite
```

## Demo Helpers

Create number of sample files:

```bash
./generate_samples.sh 2
```

Preview organization against the sample directory:

```bash
make run-samples
```

Clear generated sample files and folders:

```bash
./clear_samples.sh
```

## Notes

- The program uses `rename()` to move files.
- Test on disposable files first if the directory contains important data.
