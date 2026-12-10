// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#pragma once
// Shared profile model and configuration/launch contracts used by the manager,
// Explorer COM provider, and native regression tests.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <vector>

enum ProfileItemType : DWORD {
    ProfileFiles = 0x01,
    ProfileDirectories = 0x02,
    ProfileDrives = 0x04
};

struct ToolProfile {
    std::wstring id;
    // ParentId references a group profile. Groups may contain groups (maximum
    // logical depth: eight); SaveProfiles rejects missing parents and cycles.
    std::wstring parentId;
    std::wstring action;   // empty=ordinary executable, group=container, 7z-*=built-in archive operation.
    std::wstring name;
    std::wstring executable;
    std::wstring icon;
    std::wstring arguments;
    // Optional semicolon-separated suffix filter for files; empty means all files.
    std::wstring fileExtensions;
    DWORD itemTypes = ProfileFiles | ProfileDirectories;
    bool enabled = true;
    bool passSelectionAsList = false;
};

std::wstring GetProfileStorePath();
bool LoadProfiles(std::vector<ToolProfile>& profiles);
bool SaveProfiles(const std::vector<ToolProfile>& profiles);
bool LaunchProfile(const ToolProfile& profile, const std::vector<std::wstring>& selectedPaths, DWORD* errorCode = nullptr);
std::wstring QuoteWindowsArgument(const std::wstring& value);
std::wstring GetSevenZipActionExecutable(const std::wstring& installationExecutable, const std::wstring& action);
bool IsProfilePathSupported(const ToolProfile& profile, const std::wstring& path);
bool IsArchivePath(const std::wstring& path);
bool IsProfileFileExtensionAllowed(const ToolProfile& profile, const std::wstring& path);
