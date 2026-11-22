// ActionResult.h
// What a logic function returns: did it work, and a message to show.
// The CLI prints the message; the website sends it back to the browser.

#ifndef BIOFIX_ACTIONRESULT_H
#define BIOFIX_ACTIONRESULT_H

#include <string>

struct ActionResult {
    bool ok;
    std::string message;
};

// After a change: the normal result if the data files were saved;
// otherwise the same message with a warning, and ok = false.
inline ActionResult afterSave(bool saved, const std::string& message) {
    if (saved)
        return {true, message};
    return {false, message + "\nWarning: the change could not be saved to the data files. "
                             "Check that the data folder is not read-only or open in another program."};
}

#endif
