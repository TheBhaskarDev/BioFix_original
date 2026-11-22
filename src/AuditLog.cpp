// AuditLog.cpp
// Module owner: Bhaskar Dev

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "AuditLog.h"
#include "InputHelper.h"

using namespace std;

const string AUDIT_FILE = "audit.txt";
static string auditSource = "Command line";

void setAuditSource(const string& source) {
    auditSource = source;
}

const string& getAuditSource() {
    return auditSource;
}

// The computer's user name (Windows: USERNAME, Linux/macOS: USER).
static string currentUser() {
    const char* name = getenv("USERNAME");
    if (name == nullptr || *name == '\0')
        name = getenv("USER");
    return (name != nullptr && *name != '\0') ? name : "unknown";
}

// The '|' separates fields in the file, so it must not appear inside one.
static string clean(string text) {
    for (char& c : text)
        if (c == '|' || c == '\n' || c == '\r')
            c = '/';
    return text;
}

void auditLog(const string& action, const string& details) {
    time_t now = time(nullptr);
    char clock[6];
    strftime(clock, sizeof(clock), "%H:%M", localtime(&now));

    ofstream file(AUDIT_FILE, ios::app);          // add at the end, never rewrite
    if (!file)
        return;                                   // the change itself still worked
    file << todayDate() << " " << clock << "|" << clean(auditSource) << "|" << clean(currentUser())
         << "|" << clean(action) << "|" << clean(details) << "\n";
}

int readAuditLog(AuditEntry*& entries, int maxEntries) {
    // Read every line into a growing array, then hand back the newest ones first.
    int capacity = 64, count = 0;
    AuditEntry* all = new AuditEntry[capacity];

    ifstream file(AUDIT_FILE);
    string line;
    while (file && getline(file, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        AuditEntry entry;
        stringstream ss(line);
        getline(ss, entry.when, '|');
        getline(ss, entry.source, '|');
        getline(ss, entry.user, '|');
        getline(ss, entry.action, '|');
        getline(ss, entry.details);

        if (count == capacity) {                  // grow the array (like the heap does)
            capacity *= 2;
            AuditEntry* bigger = new AuditEntry[capacity];
            for (int i = 0; i < count; i++)
                bigger[i] = all[i];
            delete[] all;
            all = bigger;
        }
        all[count++] = entry;
    }

    int n = count < maxEntries ? count : maxEntries;
    entries = new AuditEntry[n > 0 ? n : 1];
    for (int i = 0; i < n; i++)
        entries[i] = all[count - 1 - i];          // newest first

    delete[] all;
    return n;
}

void showAuditLog() {
    AuditEntry* entries = nullptr;
    int n = readAuditLog(entries, 20);

    if (n == 0) {
        cout << "\nNo changes have been recorded yet.\n";
        delete[] entries;
        return;
    }

    cout << "\n========== LATEST CHANGES (newest first) ==========\n";
    cout << left << setw(18) << "When" << setw(14) << "From" << setw(12) << "User"
         << setw(24) << "Action" << "Details\n";
    cout << string(96, '-') << "\n";

    for (int i = 0; i < n; i++)
        cout << left << setw(18) << entries[i].when << setw(14) << entries[i].source
             << setw(12) << entries[i].user.substr(0, 11) << setw(24) << entries[i].action
             << entries[i].details << "\n";

    delete[] entries;
}
