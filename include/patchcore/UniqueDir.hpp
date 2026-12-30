/*
 * PatchCore: a temporary folder that belongs to one instance only
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cerrno>
#include <cstdio>
#include <string>

#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <string.hpp>
#endif

namespace patchcore {

/** Creates `parent`/PatchCore.0001, .0002 … and returns the first one this call created itself; empty if it cannot.
Asking first whether the folder exists is not enough: two instances started together (a DAW with plugins in separate
processes) both saw it free, shared it, and one opened the other's patch. */
inline std::string createUniqueDir(const std::string& parent) {
	for (int i = 1; i < 1000000; ++i) {
		char name[32];
		std::snprintf(name, sizeof(name), "PatchCore.%04d", i);
#ifdef _WIN32
		const std::string path = parent + "\\" + name;
		if (::_wmkdir(rack::string::UTF8toUTF16(path).c_str()) == 0)
			return path;
#else
		const std::string path = parent + "/" + name;
		if (::mkdir(path.c_str(), 0700) == 0)
			return path;
#endif
		if (errno != EEXIST)
			break;
	}
	return std::string();
}

} // namespace patchcore
