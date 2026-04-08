#pragma once

#include <cstddef>
#include <string>

struct SortResult
{
	std::size_t totalFilesChecked = 0;
	std::size_t audioFilesFound = 0;
	std::size_t filesMoved = 0;
	std::size_t filesPlannedToMove = 0;
	std::size_t duplicatesSkipped = 0;
	std::size_t failures = 0;
};

class FileSorter
{
public:
	SortResult SortAudioFiles(const std::string& sourceRoot, const std::string& destinationRoot, bool previewOnly = false) const;
	static bool IsSupportedAudioFile(const std::string& filePath);
	static bool IsPathInsideDirectory(const std::string& childPath, const std::string& parentPath);
};

