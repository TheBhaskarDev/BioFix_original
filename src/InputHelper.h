// InputHelper.h
// Safe input functions used by every screen.
// They fix two old bugs: letters typed at a number prompt made the program
// loop forever, and a '|' typed in a name broke the saved files.
// Module owner: Bhaskar Dev

#ifndef BIOFIX_INPUTHELPER_H
#define BIOFIX_INPUTHELPER_H

#include <string>

// Asks again until a whole number is typed. Returns 0 if the input has ended.
int readInt(const std::string& prompt);

// Asks again until some text without '|' is typed. Returns "" if the input has ended.
std::string readText(const std::string& prompt);

// Asks again until a real date in the form YYYY-MM-DD is typed. Returns "" if the input has ended.
std::string readDate(const std::string& prompt);

bool inputEnded();                                   // true after the last line of input
std::string trim(const std::string& s);                        // removes spaces at both ends
bool isValidText(const std::string& s);                   // not empty, no '|', at most 60 characters
bool isNumber(const std::string& s);                      // only digits, at least one
bool isValidDate(const std::string& date);                // YYYY-MM-DD and a real calendar day
int daysBetween(const std::string& from, const std::string& to);   // number of days from 'from' to 'to'
std::string todayDate();                                  // this computer's date, YYYY-MM-DD
std::string toLower(std::string s);
bool containsText(const std::string& text, const std::string& word); // ignores capital letters

#endif
