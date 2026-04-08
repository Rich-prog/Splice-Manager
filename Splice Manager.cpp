// Splice Manager.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <iostream>
#include <objbase.h>
#include <shlobj.h>
#include <string>
#include <windows.h>
#include "FileSorter.h"

namespace
{
    
    void PrintAppGuide()
    {
        // Prints instructions and information about the application to the console
        std::cout << "Splice Manager organizes audio files into one destination folder.\n";
        std::cout << "\n";
        std::cout << "Supported formats: .wav, .mp3, .flac, .aiff, .m4a, .ogg\n";
        std::cout << "\n";
        std::cout << "How to use:\n";
        std::cout << "  1. Choose a source folder when prompted.\n";
        std::cout << "  2. Choose a destination folder where audio files should be collected.\n";
        std::cout << "  3. Choose preview mode (y) to simulate, or normal mode (n) to move files.\n";
        std::cout << "\n";
        std::cout << "What happens during sorting:\n";
        std::cout << "  - The app scans the source folder recursively.\n";
        std::cout << "  - Only supported audio files are considered.\n";
        std::cout << "  - Files already existing in destination are skipped as duplicates.\n";
        std::cout << "  - A final summary is printed with totals and any failures.\n";
        std::cout << "\n";
    }

    int CALLBACK BrowseFolderCallback(HWND hwnd, UINT msg, LPARAM, LPARAM data)
    {
        if (msg == BFFM_INITIALIZED && data != 0)
        {
            const char* initialPath = reinterpret_cast<const char*>(data);
            SendMessageA(hwnd, BFFM_SETSELECTIONA, TRUE, reinterpret_cast<LPARAM>(initialPath));
        }

        return 0;
    }

    bool PickFolder(std::string& outPath, const char* title, const std::string& initialPath = "")
    {
        BROWSEINFOA browseInfo = {};
        browseInfo.hwndOwner = nullptr;
        browseInfo.lpszTitle = title;
        browseInfo.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        browseInfo.lpfn = BrowseFolderCallback;
        browseInfo.lParam = reinterpret_cast<LPARAM>(initialPath.c_str());

        LPITEMIDLIST itemIdList = SHBrowseForFolderA(&browseInfo);
        if (itemIdList == nullptr)
        {
            return false;
        }

        char selectedPath[MAX_PATH] = { 0 };
        const int gotPath = SHGetPathFromIDListA(itemIdList, selectedPath);
        CoTaskMemFree(itemIdList);

        if (!gotPath)
        {
            return false;
        }

        outPath = selectedPath;
        return true;
    }

    bool IsDirectory(const std::string& path)
    {
        const DWORD attributes = GetFileAttributesA(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
    }

    bool EnsureDirectoryExists(const std::string& path)
    {
        if (path.empty())
        {
            return false;
        }

        std::string normalized = path;
        for (char& ch : normalized)
        {
            if (ch == '/')
            {
                ch = '\\';
            }
        }

        if (IsDirectory(normalized))
        {
            return true;
        }

        std::size_t index = 0;
        if (normalized.size() > 1 && normalized[1] == ':')
        {
            index = 2;
            if (normalized.size() > 2 && normalized[2] == '\\')
            {
                index = 3;
            }
        }

        for (; index < normalized.size(); ++index)
        {
            if (normalized[index] != '\\')
            {
                continue;
            }

            const std::string partial = normalized.substr(0, index);
            if (!partial.empty())
            {
                CreateDirectoryA(partial.c_str(), nullptr);
            }
        }

        if (!CreateDirectoryA(normalized.c_str(), nullptr))
        {
            const DWORD error = GetLastError();
            if (error != ERROR_ALREADY_EXISTS)
            {
                return false;
            }
        }

        return IsDirectory(normalized);
    }
}

int main()
{
    std::cout << "Splice Manager\n";
    std::cout << "===============================\n";
    PrintAppGuide();

    HRESULT comStatus = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(comStatus))
    {
        std::cout << "Could not initialize Windows folder picker.\n";
        return 1;
    }

    std::string sourceInput;
    std::string destinationInput;
    std::string previewInput;

    if (!PickFolder(sourceInput, "Select Source Folder"))
    {
        std::cout << "Source folder selection cancelled.\n";
        CoUninitialize();
        return 1;
    }

    if (!PickFolder(destinationInput, "Select Destination Folder", sourceInput))
    {
        std::cout << "Destination folder selection cancelled.\n";
        CoUninitialize();
        return 1;
    }

    CoUninitialize();

    std::cout << "Source: " << sourceInput << "\n";
    std::cout << "Destination: " << destinationInput << "\n";
    std::cout << "Preview only? (y/n): ";
    std::getline(std::cin, previewInput);

    const bool previewOnly = !previewInput.empty() &&
        (previewInput[0] == 'y' || previewInput[0] == 'Y');

    if (sourceInput.empty() || destinationInput.empty())
    {
        std::cout << "Both source and destination paths are required.\n";
        return 1;
    }

    if (!IsDirectory(sourceInput))
    {
        std::cout << "Source folder does not exist or is not a directory.\n";
        return 1;
    }

    if (!EnsureDirectoryExists(destinationInput))
    {
        std::cout << "Could not create destination folder.\n";
        return 1;
    }

    FileSorter sorter;
    const SortResult result = sorter.SortAudioFiles(sourceInput, destinationInput, previewOnly);

    if (previewOnly)
    {
        std::cout << "\nPreview complete. No files were moved.\n";
    }
    else
    {
        std::cout << "\nSort complete.\n";
    }

    std::cout << "Files checked: " << result.totalFilesChecked << "\n";
    std::cout << "Audio files found: " << result.audioFilesFound << "\n";
    if (previewOnly)
    {
        std::cout << "Files planned to move: " << result.filesPlannedToMove << "\n";
    }
    else
    {
        std::cout << "Files moved: " << result.filesMoved << "\n";
    }
    std::cout << "Duplicates skipped: " << result.duplicatesSkipped << "\n";
    std::cout << "Failures: " << result.failures << "\n";
}