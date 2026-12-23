#include <Windows.h>

#include <string>

#include "component/botlib/logging.hpp"

std::string HostFolder()
{
	char path[MAX_PATH] = { 0 };
	const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
	if (!length || length >= MAX_PATH)
	{
		return "";
	}

	std::string resolved(path, length);
	const size_t slash = resolved.find_last_of("\\/");
	if (slash == std::string::npos)
	{
		return "";
	}

	const std::string folder = resolved.substr(0, slash + 1) + "consolation\\";
	CreateDirectoryA(folder.c_str(), nullptr);

	return folder;
}
