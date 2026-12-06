// PassGuard GUI: Password Strength Checker (raylib version)
// Three tabs: Check a password, Generate a password, Check a file.
// raylib redraws the window about 60 times per second. Each pass through the
// main loop we (1) read input, (2) update data, (3) draw everything.
// Buttons and checkboxes are "immediate mode": drawing one also tells us
// whether it was clicked this frame.

#include "raylib.h"
#include "passguard_logic.h"

const int SCREEN_WIDTH = 680;
const int SCREEN_HEIGHT = 560;
const size_t MAX_INPUT = 64;        // longest password the box accepts
const size_t MAX_FILENAME = 100;    // longest file name the box accepts
const int ROW_HEIGHT = 24;          // height of one row in the file results
const int VISIBLE_ROWS = 9;         // rows shown at once in the file results

enum Tab
{
	TAB_CHECK,
	TAB_GENERATE,
	TAB_FILE
};

// One line of a checked file
struct Row
{
	string password;
	int score;
	string rating;
};

// helper functions

// Returns true on the frame the user clicks inside the rectangle
bool wasClicked(Rectangle area)
{
	return CheckCollisionPointRec(GetMousePosition(), area)
		&& IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Picks a color from the rating
Color ratingColor(const string& rating)
{
	if (rating == "Strong")
	{
		return GREEN;
	}
	if (rating == "Medium")
	{
		return ORANGE;
	}
	return RED;
}

// Draws a button. Returns true on the frame it is clicked.
bool drawButton(Rectangle area, const char* label)
{
	bool hovering = CheckCollisionPointRec(GetMousePosition(), area);
	DrawRectangleRec(area, hovering ? GRAY : LIGHTGRAY);
	DrawRectangleLinesEx(area, 2, DARKGRAY);
	int textWidth = MeasureText(label, 20);
	DrawText(label,
		static_cast<int>(area.x + (area.width - textWidth) / 2),
		static_cast<int>(area.y + (area.height - 20) / 2), 20, BLACK);
	return hovering && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Draws a checkbox with a label. Clicking the box or the label flips value.
void drawCheckbox(Rectangle box, const char* label, bool& value)
{
	Rectangle clickArea = { box.x, box.y, box.width + 10 + MeasureText(label, 20), box.height };
	if (wasClicked(clickArea))
	{
		value = !value;
	}
	DrawRectangleLinesEx(box, 2, DARKGRAY);
	if (value)
	{
		DrawRectangle(static_cast<int>(box.x) + 4, static_cast<int>(box.y) + 4,
			static_cast<int>(box.width) - 8, static_cast<int>(box.height) - 8, DARKGRAY);
	}
	DrawText(label, static_cast<int>(box.x + box.width + 10), static_cast<int>(box.y) + 2, 20, DARKGRAY);
}

// Draws the strength bar: its filled width is proportional to the score (0-100)
void drawStrengthBar(const Result& result, int x, int y, int width)
{
	Rectangle barBack = { static_cast<float>(x), static_cast<float>(y),
						  static_cast<float>(width), 28 };
	DrawRectangleRec(barBack, LIGHTGRAY);
	DrawRectangle(x, y, (width * result.score) / 100, 28, ratingColor(result.rating));
	DrawRectangleLinesEx(barBack, 2, DARKGRAY);
}

// Draws the score and rating text under a bar
void drawScoreAndRating(const Result& result, int x, int y)
{
	string scoreText = "Score: " + to_string(result.score) + " / 100";
	DrawText(scoreText.c_str(), x, y, 24, DARKGRAY);
	string ratingText = "Rating: " + result.rating;
	DrawText(ratingText.c_str(), x + 340, y, 24, ratingColor(result.rating));
}

// Handles typing into one text box. If target is nullptr, the typed
// characters are thrown away (so they don't pile up while on another tab).
void handleTyping(string* target, size_t maxLength)
{
	// GetCharPressed returns one typed character at a time (0 = none left)
	int key = GetCharPressed();
	while (key > 0)
	{
		if (target != nullptr && key >= 32 && key <= 126 && target->length() < maxLength)
		{
			target->push_back(static_cast<char>(key));
		}
		key = GetCharPressed();
	}

	if (target != nullptr && !target->empty()
		&& (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)))
	{
		target->pop_back();
	}
}

// Keeps the first maxChars characters and adds "..." if the text was longer
string shortenEnd(const string& text, size_t maxChars)
{
	if (text.length() <= maxChars)
	{
		return text;
	}
	return text.substr(0, maxChars) + "...";
}

// Keeps the last maxChars characters and adds "..." in front if it was longer
string shortenStart(const string& text, size_t maxChars)
{
	if (text.length() <= maxChars)
	{
		return text;
	}
	return "..." + text.substr(text.length() - maxChars);
}

// Reads a file of passwords (one per line) and rates each one.
// Returns false if the file could not be opened.
bool loadRows(const string& filename, const set<string>& common, vector<Row>& rows,
			  int& weak, int& medium, int& strong)
{
	rows.clear();
	weak = 0;
	medium = 0;
	strong = 0;

	ifstream fin;
	fin.open(filename);
	if (!fin)
	{
		return false;
	}

	string line;
	while (getline(fin, line))
	{
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		if (line.empty())
		{
			continue;   // skip blank lines
		}

		Result result = analyzePassword(line, common);
		Row row = { line, result.score, result.rating };
		rows.push_back(row);

		if (result.rating == "Weak") { weak++; }
		else if (result.rating == "Medium") { medium++; }
		else { strong++; }
	}
	fin.close();
	return true;
}

// Main Program

int main()
{
	InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "PassGuard - Password Strength Checker");
	SetTargetFPS(60);

	set<string> commonPasswords;
	bool fileLoaded = loadCommonPasswords("common_passwords.txt", commonPasswords);

	Tab currentTab = TAB_CHECK;

	// Check tab data
	string password;            // what the user has typed so far
	bool showPassword = false;  // false = show stars instead of characters

	// Generate tab data
	int genLength = 16;
	bool useUpper = true;
	bool useLower = true;
	bool useDigits = true;
	bool useSymbols = true;
	string generated;
	Result generatedResult = analyzePassword("", commonPasswords);
	bool generatedReady = false;
	string genMessage;

	// File tab data
	string fileName = "test_passwords.txt";
	vector<Row> rows;
	int weakCount = 0;
	int mediumCount = 0;
	int strongCount = 0;
	bool fileChecked = false;
	string fileMessage;         // error message if the file can't be opened
	int scrollRow = 0;          // first row shown in the list

	const char* tabNames[3] = { "Check", "Generate", "File" };

	while (!WindowShouldClose())
	{
		// Read input 
		// Typing goes to the text box of the current tab (if it has one)
		if (currentTab == TAB_CHECK)
		{
			handleTyping(&password, MAX_INPUT);
		}
		else if (currentTab == TAB_FILE)
		{
			handleTyping(&fileName, MAX_FILENAME);
		}
		else
		{
			handleTyping(nullptr, 0);
		}

		bool loadNow = false;   // true when the file tab should (re)check the file

		// A file dragged into the window becomes the file to check
		if (IsFileDropped())
		{
			FilePathList dropped = LoadDroppedFiles();
			if (dropped.count > 0)
			{
				fileName = dropped.paths[0];
				currentTab = TAB_FILE;
				loadNow = true;
			}
			UnloadDroppedFiles(dropped);
		}

		// Draw, and handle clicks as we draw 
		BeginDrawing();
		ClearBackground(RAYWHITE);

		DrawText("PassGuard", 40, 20, 36, DARKGRAY);
		DrawText("Use fake passwords when testing!", 220, 36, 16, GRAY);

		// Tab buttons
		for (int i = 0; i < 3; i++)
		{
			Rectangle tabArea = { 40.0f + i * 170.0f, 80, 160, 34 };
			bool active = (currentTab == i);
			DrawRectangleRec(tabArea, active ? DARKGRAY : LIGHTGRAY);
			int textWidth = MeasureText(tabNames[i], 20);
			DrawText(tabNames[i],
				static_cast<int>(tabArea.x + (tabArea.width - textWidth) / 2), 88, 20,
				active ? WHITE : DARKGRAY);
			if (wasClicked(tabArea))
			{
				currentTab = static_cast<Tab>(i);
			}
		}

		if (currentTab == TAB_CHECK)
		{
			Rectangle inputBox = { 40, 145, 600, 44 };
			DrawRectangleRec(inputBox, WHITE);
			DrawRectangleLinesEx(inputBox, 2, DARKGRAY);

			string shown = showPassword ? password : string(password.length(), '*');
			if (shown.empty())
			{
				DrawText("Start typing a password...", 52, 157, 22, LIGHTGRAY);
			}
			else
			{
				DrawText(shown.c_str(), 52, 157, 22, BLACK);
			}
			// Blinking cursor after the text
			if (static_cast<int>(GetTime() * 2) % 2 == 0)
			{
				int cursorX = 52 + MeasureText(shown.c_str(), 22) + 2;
				DrawRectangle(cursorX, 157, 2, 24, DARKGRAY);
			}

			Rectangle showBox = { 40, 205, 24, 24 };
			drawCheckbox(showBox, "Show password", showPassword);

			Rectangle clearButton = { 520, 201, 120, 32 };
			if (drawButton(clearButton, "Clear"))
			{
				password.clear();
			}

			if (password.empty())
			{
				DrawText("Waiting for a password...", 40, 270, 22, GRAY);
			}
			else
			{
				// Analyze live, every frame
				Result result = analyzePassword(password, commonPasswords);
				drawStrengthBar(result, 40, 260, 600);
				drawScoreAndRating(result, 40, 302);

				if (!result.tips.empty())
				{
					DrawText("Tips:", 40, 350, 22, DARKGRAY);
					for (size_t i = 0; i < result.tips.size(); i++)
					{
						string line = "- " + result.tips[i];
						DrawText(line.c_str(), 56, 382 + static_cast<int>(i) * 28, 20, BLACK);
					}
				}
				else
				{
					DrawText("No tips. Nice password!", 40, 350, 22, DARKGREEN);
				}
			}
		}

		else if (currentTab == TAB_GENERATE)
		{
			DrawText("Length:", 40, 152, 22, DARKGRAY);
			Rectangle minusButton = { 140, 144, 36, 36 };
			Rectangle plusButton = { 240, 144, 36, 36 };
			if (drawButton(minusButton, "-") && genLength > MIN_GEN_LENGTH)
			{
				genLength--;
			}
			DrawText(to_string(genLength).c_str(), 192, 152, 22, BLACK);
			if (drawButton(plusButton, "+") && genLength < MAX_GEN_LENGTH)
			{
				genLength++;
			}

			Rectangle upperBox = { 40, 200, 24, 24 };
			Rectangle lowerBox = { 40, 235, 24, 24 };
			Rectangle digitBox = { 40, 270, 24, 24 };
			Rectangle symbolBox = { 40, 305, 24, 24 };
			drawCheckbox(upperBox, "Uppercase letters (A-Z)", useUpper);
			drawCheckbox(lowerBox, "Lowercase letters (a-z)", useLower);
			drawCheckbox(digitBox, "Numbers (0-9)", useDigits);
			drawCheckbox(symbolBox, "Symbols (!@#$...)", useSymbols);

			Rectangle generateButton = { 40, 350, 160, 40 };
			if (drawButton(generateButton, "Generate"))
			{
				generated = generatePassword(genLength, useUpper, useLower, useDigits, useSymbols);
				if (generated.empty())
				{
					genMessage = "Choose at least one character type.";
					generatedReady = false;
				}
				else
				{
					genMessage = "";
					generatedResult = analyzePassword(generated, commonPasswords);
					generatedReady = true;
				}
			}

			if (generatedReady)
			{
				Rectangle copyButton = { 220, 350, 120, 40 };
				if (drawButton(copyButton, "Copy"))
				{
					SetClipboardText(generated.c_str());
					genMessage = "Copied to clipboard.";
				}

				int fontSize = (generated.length() <= 36) ? 24 : 16;
				DrawText(generated.c_str(), 40, 408, fontSize, BLACK);
				drawStrengthBar(generatedResult, 40, 450, 600);
				drawScoreAndRating(generatedResult, 40, 486);
			}

			if (!genMessage.empty())
			{
				DrawText(genMessage.c_str(), 360, 361, 18, generatedReady ? DARKGREEN : RED);
			}
		}

		// File Tab
		else
		{
			Rectangle fileBox = { 40, 145, 470, 40 };
			DrawRectangleRec(fileBox, WHITE);
			DrawRectangleLinesEx(fileBox, 2, DARKGRAY);
			DrawText(shortenStart(fileName, 38).c_str(), 50, 155, 20, BLACK);
			if (static_cast<int>(GetTime() * 2) % 2 == 0)
			{
				int cursorX = 50 + MeasureText(shortenStart(fileName, 38).c_str(), 20) + 2;
				DrawRectangle(cursorX, 155, 2, 22, DARKGRAY);
			}

			Rectangle checkButton = { 520, 145, 120, 40 };
			if (drawButton(checkButton, "Check file") || IsKeyPressed(KEY_ENTER))
			{
				loadNow = true;
			}
			DrawText("Type a file name (one password per line) or drag a .txt file here.",
					 40, 195, 16, GRAY);

			if (loadNow)
			{
				fileChecked = true;
				scrollRow = 0;
				if (loadRows(fileName, commonPasswords, rows, weakCount, mediumCount, strongCount))
				{
					fileMessage = "";
				}
				else
				{
					fileMessage = "Could not open \"" + shortenStart(fileName, 30) + "\".";
				}
			}

			if (fileChecked && !fileMessage.empty())
			{
				DrawText(fileMessage.c_str(), 40, 222, 20, RED);
			}
			else if (fileChecked)
			{
				string summary = "Checked " + to_string(rows.size()) + " passwords: "
					+ to_string(weakCount) + " weak, " + to_string(mediumCount)
					+ " medium, " + to_string(strongCount) + " strong.";
				DrawText(summary.c_str(), 40, 222, 20, DARKGRAY);

				// Scrolling with the mouse wheel or arrow keys
				int maxScroll = 0;
				if (static_cast<int>(rows.size()) > VISIBLE_ROWS)
				{
					maxScroll = static_cast<int>(rows.size()) - VISIBLE_ROWS;
				}
				scrollRow -= static_cast<int>(GetMouseWheelMove()) * 3;
				if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) { scrollRow++; }
				if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) { scrollRow--; }
				if (scrollRow < 0) { scrollRow = 0; }
				if (scrollRow > maxScroll) { scrollRow = maxScroll; }

				DrawText("Password", 48, 252, 18, DARKGRAY);
				DrawText("Result", 420, 252, 18, DARKGRAY);
				for (int i = 0; i < VISIBLE_ROWS; i++)
				{
					int index = scrollRow + i;
					if (index >= static_cast<int>(rows.size()))
					{
						break;
					}
					int y = 275 + i * ROW_HEIGHT;
					if (i % 2 == 0)
					{
						DrawRectangle(40, y, 600, ROW_HEIGHT, Color{ 240, 240, 240, 255 });
					}
					DrawText(shortenEnd(rows[index].password, 28).c_str(), 48, y + 3, 18, BLACK);
					string resultText = rows[index].rating + " (" + to_string(rows[index].score) + ")";
					DrawText(resultText.c_str(), 420, y + 3, 18, ratingColor(rows[index].rating));
				}

				if (static_cast<int>(rows.size()) > VISIBLE_ROWS)
				{
					string position = "Rows " + to_string(scrollRow + 1) + "-"
						+ to_string(scrollRow + VISIBLE_ROWS) + " of " + to_string(rows.size())
						+ " (scroll with the mouse wheel)";
					DrawText(position.c_str(), 40, 497, 16, GRAY);
				}
			}
		}

		// Warning if the common password file is missing
		if (!fileLoaded)
		{
			DrawText("common_passwords.txt not found: common-password check is off.",
					 40, 535, 16, RED);
		}

		EndDrawing();
	}

	CloseWindow();
	return 0;
}
