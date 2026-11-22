// SafeFile.h
// Saving a whole text file safely: the content is written to "name.tmp" first,
// and only when that worked is it swapped in for the real file. A crash or power
// cut during saving can then never leave a half-written data file.
// Module owner: Satyam Tripathy

#ifndef BIOFIX_SAFEFILE_H
#define BIOFIX_SAFEFILE_H

#include <string>

// Returns false if the file could not be written (then the old file is unchanged).
bool saveTextFile(const std::string& path, const std::string& content);

#endif
