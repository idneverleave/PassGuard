// passguard_logic.h
// The password checking logic, shared by the GUI.
// None of these functions use cin/cout, so any interface can call them.

#ifndef PASSGUARD_LOGIC_H
#define PASSGUARD_LOGIC_H

#include <string>
#include <vector>
#include <set>
#include <fstream>
#include <cctype>
#include <random>
#include <algorithm>
#include <ctime>

using namespace std;

const int MAX_LENGTH_POINTS = 40;   // points for length
const int FULL_LENGTH = 12;         // length that earns all length points
const int TYPE_POINTS = 15;         // points for each character type
const int COMMON_SCORE_CAP = 20;    // highest score a common password can get
const int MIN_LENGTH = 8;            // shorter passwords can never beat Weak
const int SHORT_SCORE_CAP = 39;     // highest score a too short password can get
const int MIN_GEN_LENGTH = 8;       // shortest generated password
const int MAX_GEN_LENGTH = 64;      // longest generated password

struct Result
{
	int score;
	string rating;
	bool isCommon;
	vector<string> tips;
};

// Returns a lowercase copy of text
inline string toLowerCase(const string& text)
{
	string tempLower = text;
	for (size_t i = 0; i < tempLower.length(); i++)
	{
		tempLower[i] = static_cast<char>(tolower(static_cast<unsigned char>(tempLower[i])));
	}
	return tempLower;
}

// Reads one password per line from the file into the set.
// Returns false if the file could not be opened.
inline bool loadCommonPasswords(const string& filename, set<string>& common)
{
	ifstream fin;
	fin.open(filename);
	if (!fin)
	{
		return false;
	}

	string line;
	while (getline(fin, line))
	{
		// Remove a trailing '\r' (Windows line endings)
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		if (!line.empty())
		{
			common.insert(toLowerCase(line));
		}
	}
	fin.close();
	return true;
}

// Scores a password out of 100 and builds feedback tips
inline Result analyzePassword(const string& password, const set<string>& common)
{
	Result result;
	result.score = 0;
	result.isCommon = false;

	bool hasUpper = false;
	bool hasLower = false;
	bool hasDigit = false;
	bool hasSymbol = false;

	for (size_t i = 0; i < password.length(); i++)
	{
		unsigned char c = static_cast<unsigned char>(password[i]);
		if (isupper(c))
		{
			hasUpper = true;
		}
		else if (islower(c))
		{
			hasLower = true;
		}
		else if (isdigit(c))
		{
			hasDigit = true;
		}
		else
		{
			hasSymbol = true;
		}
	}

	// Length points: scales up to FULL_LENGTH characters
	int counted = static_cast<int>(password.length());
	if (counted > FULL_LENGTH)
	{
		counted = FULL_LENGTH;
	}
	result.score += (counted * MAX_LENGTH_POINTS) / FULL_LENGTH;

	// Character variety points
	if (hasUpper) { result.score += TYPE_POINTS; }
	if (hasLower) { result.score += TYPE_POINTS; }
	if (hasDigit) { result.score += TYPE_POINTS; }
	if (hasSymbol) { result.score += TYPE_POINTS; }

	// Tips
	if (static_cast<int>(password.length()) < FULL_LENGTH)
	{
		result.tips.push_back("Make it at least 12 characters long.");
	}
	if (!hasUpper) { result.tips.push_back("Add an uppercase letter."); }
	if (!hasLower) { result.tips.push_back("Add a lowercase letter."); }
	if (!hasDigit) { result.tips.push_back("Add a number."); }
	if (!hasSymbol) { result.tips.push_back("Add a symbol (like ! or #)."); }

	// Common-password check overrides everything else
	if (common.count(toLowerCase(password)) > 0)
	{
		result.isCommon = true;
		if (result.score > COMMON_SCORE_CAP)
		{
			result.score = COMMON_SCORE_CAP;
		}
		result.tips.insert(result.tips.begin(),
			"This is a very common password. Pick something unique.");
	}

	// Very short passwords can never be better than Weak
	if (static_cast<int>(password.length()) < MIN_LENGTH && result.score > SHORT_SCORE_CAP)
	{
		result.score = SHORT_SCORE_CAP;
	}

	// Rating
	if (result.isCommon || result.score < 40)
	{
		result.rating = "Weak";
	}
	else if (result.score < 70)
	{
		result.rating = "Medium";
	}
	else
	{
		result.rating = "Strong";
	}

	return result;
}

// Builds a random password of the given length using the chosen character
// types. It always includes at least one of each chosen type.
// Returns an empty string if no type is chosen or the length is too short.
inline string generatePassword(int length, bool useUpper, bool useLower,
								bool useDigits, bool useSymbols)
{
	// Seed the random generator once, mixing a random device with the clock
	static mt19937 rng(random_device{}() ^ static_cast<unsigned>(time(nullptr)));

	vector<string> pools;
	if (useUpper) { pools.push_back("ABCDEFGHIJKLMNOPQRSTUVWXYZ"); }
	if (useLower) { pools.push_back("abcdefghijklmnopqrstuvwxyz"); }
	if (useDigits) { pools.push_back("0123456789"); }
	if (useSymbols) { pools.push_back("!@#$%^&*()-_=+?"); }

	if (pools.empty() || length < static_cast<int>(pools.size()))
	{
		return "";
	}

	string allChars;
	string password;
	for (size_t i = 0; i < pools.size(); i++)
	{
		allChars += pools[i];
		// One guaranteed character from each chosen type
		uniform_int_distribution<size_t> pick(0, pools[i].length() - 1);
		password.push_back(pools[i][pick(rng)]);
	}

	// Fill the rest from all chosen characters
	uniform_int_distribution<size_t> pickAny(0, allChars.length() - 1);
	while (static_cast<int>(password.length()) < length)
	{
		password.push_back(allChars[pickAny(rng)]);
	}

	// Shuffle so the guaranteed characters are not always at the start
	shuffle(password.begin(), password.end(), rng);
	return password;
}

#endif
