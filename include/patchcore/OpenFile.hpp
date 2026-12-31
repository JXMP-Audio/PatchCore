/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// The patch given on the command line: what a double-click on a .vcv file starts the app with.

#pragma once

#include <cstdio>
#include <string>
#include <vector>

#ifdef _WIN32
# ifndef NOMINMAX
#  define NOMINMAX
# endif
# include <windows.h>
# include <shellapi.h>
#endif

namespace patchcore {

/** The first .vcv file among the arguments (args[0] is the program), "" if there is none */
inline std::string patchArgument(const std::vector<std::string>& args) {
	for (size_t i = 1; i < args.size(); ++i) {
		const std::string& a = args[i];
		if (a.size() < 5)
			continue;
		const char* const e = a.c_str() + a.size() - 4;
		if (e[0] == '.' && (e[1] | 32) == 'v' && (e[2] | 32) == 'c' && (e[3] | 32) == 'v')
			return a;
	}
	return "";
}

/** This process' command line in UTF-8, empty when unknown. On Windows main()'s own argv is ANSI and loses names
outside the system's code page. */
inline std::vector<std::string> commandLine() {
	std::vector<std::string> args;
#if defined(_WIN32)
	int n = 0;
	if (LPWSTR* const w = CommandLineToArgvW(GetCommandLineW(), &n)) {
		for (int i = 0; i < n; ++i) {
			std::string s;
			const int len = WideCharToMultiByte(CP_UTF8, 0, w[i], -1, nullptr, 0, nullptr, nullptr);
			if (len > 1) {
				s.resize(len);
				WideCharToMultiByte(CP_UTF8, 0, w[i], -1, &s[0], len, nullptr, nullptr);
				s.resize(len - 1);
			}
			args.push_back(s);
		}
		LocalFree(w);
	}
#elif defined(__linux__)
	if (std::FILE* const f = std::fopen("/proc/self/cmdline", "rb")) {
		std::string s;
		int c;
		while ((c = std::fgetc(f)) != EOF) {
			if (c != 0) {
				s += (char) c;
				continue;
			}
			args.push_back(s);
			s.clear();
		}
		std::fclose(f);
	}
#endif
	return args;
}

} // namespace patchcore
