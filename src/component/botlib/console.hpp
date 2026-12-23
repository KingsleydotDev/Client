#pragma once

namespace console {
	void Init();
	void Print(const char* format, ...);

	void SetSink(void (*sink)(const char* text));

	void Trace(const char* format, ...);
}
