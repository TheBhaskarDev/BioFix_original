// SafeFile.cpp
// Module owner: Satyam Tripathy

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>      // MoveFileExA; must come before other headers
#endif

#include <cstdio>
#include <fstream>
#include "SafeFile.h"

// Replace 'to' with 'from' in one step.
// (On Windows, std::rename cannot overwrite an existing file, so MoveFileEx is used.)
static bool replaceFile(const std::string& from, const std::string& to) {
#ifdef _WIN32
    return MoveFileExA(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return std::rename(from.c_str(), to.c_str()) == 0;
#endif
}

bool saveTextFile(const std::string& path, const std::string& content) {
    std::string temp = path + ".tmp";

    {
        std::ofstream out(temp);
        if (!out)
            return false;
        out << content;
        out.flush();
        if (!out) {                     // e.g. the disk is full
            out.close();
            std::remove(temp.c_str());
            return false;
        }
    }                                   // the file is closed here

    if (!replaceFile(temp, path)) {
        std::remove(temp.c_str());
        return false;
    }
    return true;
}
