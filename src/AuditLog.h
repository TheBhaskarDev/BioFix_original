// AuditLog.h
// A record of every change: when, from where (command line or website),
// which computer user, what was done, and the details. Kept in audit.txt.
// (BioFix has no logins, so "who" is the user name of the computer.)
// Module owner: Bhaskar Dev

#ifndef BIOFIX_AUDITLOG_H
#define BIOFIX_AUDITLOG_H

#include <string>

struct AuditEntry {
    std::string when;      // YYYY-MM-DD HH:MM
    std::string source;    // "Command line", "Website" or "System"
    std::string user;
    std::string action;
    std::string details;
};

// Set once by main() or the web server; every entry after that uses it.
void setAuditSource(const std::string& source);
const std::string& getAuditSource();

// Adds one line to audit.txt.
void auditLog(const std::string& action, const std::string& details);

// Fills a new array with the newest entries first (at most 'maxEntries').
// Returns how many. The caller must delete[] the array.
int readAuditLog(AuditEntry*& entries, int maxEntries);

// Menu option 19: the latest changes, newest first.
void showAuditLog();

#endif
