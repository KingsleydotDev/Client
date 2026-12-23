#include "component/botlib/console.hpp"

#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <mutex>
#include <string>

static std::mutex logMutex;
static FILE* logFile = nullptr;
static void (*consoleSink)(const char*) = nullptr;

static std::string DllDirectory() {
	char path[MAX_PATH]{};
	HMODULE self = nullptr;

	GetModuleHandleExA(
		GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCSTR>(&DllDirectory), &self);
	GetModuleFileNameA(self, path, MAX_PATH);

	const std::string modulePath(path);
	const auto separator = modulePath.find_last_of("\\/");
	if (separator == std::string::npos) {
		return ".";
	}
	return modulePath.substr(0, separator);
}

static std::string LogDirectory() {
	const auto root = DllDirectory() + "\\consolation";
	const auto bots = root + "\\Bots";
	CreateDirectoryA(root.c_str(), nullptr);
	CreateDirectoryA(bots.c_str(), nullptr);
	return bots;
}

namespace console {
	void Init() {
		std::lock_guard<std::mutex> lock(logMutex);
		if (logFile) {
			return;
		}

		const auto path = LogDirectory() + "\\bots.log";
		logFile = std::fopen(path.c_str(), "w");
	}

	void Print(const char* format, ...) {
		char line[2048];
		va_list args;
		va_start(args, format);
		vsnprintf(line, sizeof(line), format, args);
		va_end(args);

		void (*sink)(const char*) = nullptr;
		{
			std::lock_guard<std::mutex> lock(logMutex);
			OutputDebugStringA(line);
			OutputDebugStringA("\n");
			if (logFile) {
				std::fprintf(logFile, "%s\n", line);
				std::fflush(logFile);
			}

			sink = consoleSink;
		}

		if (sink) {
			sink(line);
		}
	}

	void SetSink(void (*sink)(const char* text)) {
		std::lock_guard<std::mutex> lock(logMutex);
		consoleSink = sink;
	}

	void Trace(const char* format, ...) {
		char line[1024];

		va_list args;
		va_start(args, format);
		const int written = vsnprintf(line, sizeof(line) - 2, format, args);
		va_end(args);

		if (written <= 0) {
			return;
		}

		line[written] = '\n';
		line[written + 1] = '\0';

		const auto path = LogDirectory() + "\\bots_trace.log";

		const HANDLE file = CreateFileA(path.c_str(), FILE_APPEND_DATA,
			FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
			FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			return;
		}

		DWORD put = 0;
		WriteFile(file, line, static_cast<DWORD>(written + 1), &put, nullptr);
		CloseHandle(file);
	}
}
