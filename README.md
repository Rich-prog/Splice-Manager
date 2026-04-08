# Splice Manager

Splice Manager is a Windows C++ utility that scans a source folder (including subfolders), finds supported audio files, and moves them into a single destination folder.

The app currently uses native Windows APIs for folder selection and file operations.

## Features

- Folder picker for source and destination
- Recursive scan of source directory
- Supported audio formats:
  - `.wav`
  - `.mp3`
  - `.flac`
  - `.aiff`
  - `.m4a`
  - `.ogg`
- Duplicate protection (skips files if the same filename already exists in destination)
- Preview mode (`y`) to simulate moves without changing files
- Summary report with totals and failures

## How It Works

1. The app opens a folder picker for the source folder.
2. The app opens a folder picker for the destination folder.
3. You choose preview mode (`y` or `n`).
4. The app scans recursively from source.
5. Non-audio files are ignored.
6. Duplicate destination filenames are skipped.
7. Matching audio files are moved to destination (unless preview mode is enabled).
8. A final summary is printed.

## Build

### Option 1: Visual Studio (recommended)

- Open the project in Visual Studio.
- Build from the IDE (`Build > Build Solution`) or run with `Ctrl+F5`.

### Option 2: MinGW g++

From the project folder, run:

```powershell
& 'C:\MinGW\bin\g++.exe' -std=c++17 -g '.\Splice Manager.cpp' '.\FileSorter.cpp' -lole32 -lshell32 -o '.\Splice Manager.exe'
```

## Run

```powershell
.\Splice Manager.exe
```

Follow the prompts in the terminal:

- Select source folder
- Select destination folder
- Enter `y` for preview mode, or `n` to perform moves

## Output Summary

At the end, the app prints:

- Files checked
- Audio files found
- Files planned to move (preview mode)
- Files moved (normal mode)
- Duplicates skipped
- Failures

## Notes

- This app is Windows-only due to Win32 folder picker and file APIs.
- Moves are filename-based in the destination root; folder structure is not preserved.
- If source and destination overlap, destination content is skipped during scanning.

## License

See [LICENSE](LICENSE).
