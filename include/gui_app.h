#ifndef GUI_APP_H
#define GUI_APP_H

#include <map>
#include <string>
#include <vector>

#include "compare.h"
#include "filesystem.h"
#include "imgui.h"

// The whole screen of the simulator. All real work is done by FileSystem;
// this class only draws things and calls FileSystem functions.
class GuiApp {
public:
    static void applyTheme();                 // colors, rounded corners
    void setTitleFont(ImFont* font) { titleFont = font; }

    void draw(float width, float height);     // called once per frame
    void loadDemoData();                      // fills the disk with examples

private:
    // ----- the parts of the screen -----
    void drawHeader();
    void drawExplorer(float width, float height);
    void drawDiskMap(float width, float height);
    void drawDetails(float width, float height);
    void drawLog(float height);
    void drawComparePopup();

    // ----- small pieces used by the parts above -----
    void methodButton(const char* label, AllocationStrategy strategy);
    void drawDiskGrid(float cell);
    void drawLegend();
    void drawStats();

    // ----- actions -----
    void select(const std::string& name, bool isDirectory);
    void clearSelection();
    void loadEditor();
    void report(bool ok, const std::string& message);

    int colorFor(const std::string& path);

    FileSystem fs;
    ImFont* titleFont = nullptr;

    // what the user has selected in the explorer
    std::string selected;
    bool selectedIsDirectory = false;

    // text boxes
    std::string newName;
    std::string renameTo;
    std::string editorText;
    int testBlocks = 5;

    // activity log
    struct LogEntry {
        bool ok;
        std::string text;
    };
    std::vector<LogEntry> log;
    bool scrollLog = false;

    // every file gets its own color on the disk map
    std::map<std::string, int> fileColors;

    // compare window
    bool openCompare = false;
    std::vector<CompareRow> compareRows;
};

#endif
