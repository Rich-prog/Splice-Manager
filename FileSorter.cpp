#include "FileSorter.h"

#include <algorithm>
#include <cctype>
#include <windows.h>
#include <string>
#include <unordered_set>
#include <vector>

namespace
{
    // Helper functions for path manipulation and file collection
    // Normalizes a path by replacing forward slashes with backslashes and removing trailing backslashes
	std::string NormalizePath(std::string path)
	{
		std::replace(path.begin(), path.end(), '/', '\\');

		while (path.size() > 3 && !path.empty() && path.back() == '\\')
		{
			path.pop_back();
		}

		return path;
	}

    // Joins two path components, ensuring there is exactly one backslash between them
	std::string JoinPath(const std::string& left, const std::string& right)
	{
		if (left.empty())
		{
			return right;
		}

		if (left.back() == '\\' || left.back() == '/')
		{
			return left + right;
		}

		return left + "\\" + right;
	}

    // Extracts the file name from a full path
	std::string FileNameFromPath(const std::string& fullPath)
	{
		const std::string normalized = NormalizePath(fullPath);
		const std::size_t pos = normalized.find_last_of('\\');
		if (pos == std::string::npos)
		{
			return normalized;
		}

		return normalized.substr(pos + 1);
	}

    // Returns a set of supported audio file extensions
	std::unordered_set<std::string> GetSupportedExtensions()
	{
		return { ".wav", ".mp3", ".flac", ".aiff", ".m4a", ".ogg" };
	}

    // Converts a string to lowercase
	std::string ToLower(std::string value)
	{
		std::transform(value.begin(), value.end(), value.begin(),
			[](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
		return value;
	}

    // Recursively collects supported audio files from the source directory, skipping any that are inside the destination directory
	void CollectAudioFiles(
		const std::string& currentDirectory,
		const std::string& destinationDirectory,
		std::vector<std::string>& audioFiles,
		SortResult& result)
	{
		const std::string searchPattern = JoinPath(currentDirectory, "*");

		WIN32_FIND_DATAA findData;
		HANDLE findHandle = FindFirstFileA(searchPattern.c_str(), &findData);
		if (findHandle == INVALID_HANDLE_VALUE)
		{
			++result.failures;
			return;
		}

		do
		{
			const std::string name = findData.cFileName;
			if (name == "." || name == "..")
			{
				continue;
			}

			const std::string fullPath = JoinPath(currentDirectory, name);

			if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				if (!FileSorter::IsPathInsideDirectory(fullPath, destinationDirectory))
				{
					CollectAudioFiles(fullPath, destinationDirectory, audioFiles, result);
				}

				continue;
			}

			++result.totalFilesChecked;

			if (FileSorter::IsPathInsideDirectory(fullPath, destinationDirectory))
			{
				continue;
			}

			if (!FileSorter::IsSupportedAudioFile(fullPath))
			{
				continue;
			}

			++result.audioFilesFound;
			audioFiles.push_back(fullPath);
		} while (FindNextFileA(findHandle, &findData) != 0);

		FindClose(findHandle);
	}
}

// Implementation of FileSorter methods
SortResult FileSorter::SortAudioFiles(const std::string& sourceRoot, const std::string& destinationRoot, bool previewOnly) const
{
	SortResult result;
	std::vector<std::string> audioFiles;

	const std::string normalizedSource = NormalizePath(sourceRoot);
	const std::string normalizedDestination = NormalizePath(destinationRoot);

	CollectAudioFiles(normalizedSource, normalizedDestination, audioFiles, result);

	for (const auto& audioFile : audioFiles)
	{
		const std::string target = JoinPath(normalizedDestination, FileNameFromPath(audioFile));
		const DWORD targetAttrs = GetFileAttributesA(target.c_str());

		if (targetAttrs != INVALID_FILE_ATTRIBUTES)
		{
			++result.duplicatesSkipped;
			continue;
		}

		++result.filesPlannedToMove;

		if (previewOnly)
		{
			continue;
		}

		if (!MoveFileExA(audioFile.c_str(), target.c_str(), MOVEFILE_COPY_ALLOWED))
		{
			++result.failures;
			continue;
		}

		++result.filesMoved;
	}

	return result;
}

bool FileSorter::IsSupportedAudioFile(const std::string& filePath)
{
	static const std::unordered_set<std::string> kExtensions = GetSupportedExtensions();
	const std::string fileName = FileNameFromPath(filePath);
	const std::size_t dot = fileName.find_last_of('.');
	if (dot == std::string::npos)
	{
		return false;
	}

	const std::string ext = ToLower(fileName.substr(dot));
	return kExtensions.find(ext) != kExtensions.end();
}

bool FileSorter::IsPathInsideDirectory(const std::string& childPath, const std::string& parentPath)
{
	std::string normalizedChild = ToLower(NormalizePath(childPath));
	std::string normalizedParent = ToLower(NormalizePath(parentPath));

	if (normalizedParent.empty())
	{
		return false;
	}

	if (normalizedParent.back() != '\\')
	{
		normalizedParent.push_back('\\');
	}

	if (normalizedChild == normalizedParent.substr(0, normalizedParent.size() - 1))
	{
		return true;
	}

	return normalizedChild.find(normalizedParent) == 0;
}
