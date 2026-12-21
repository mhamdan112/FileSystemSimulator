#include "gui_app.h"

#include <algorithm>
#include <cstdio>
#include <set>

#include "imgui_stdlib.h"

// ---------------------------------------------------------------
// colors
// ---------------------------------------------------------------

static ImVec4 rgb(int r, int g, int b, int a = 255) {
    return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}

static const ImVec4 ACCENT = rgb(82, 148, 226);
static const ImVec4 GREEN  = rgb(110, 200, 140);
static const ImVec4 RED    = rgb(235, 105, 105);
static const ImVec4 YELLOW = rgb(235, 190, 90);

// one color per file on the disk map
static const ImU32 FILE_COLORS[] = {
    IM_COL32(86, 156, 214, 255),  IM_COL32(106, 190, 130, 255),
    IM_COL32(232, 170, 80, 255),  IM_COL32(200, 120, 200, 255),
    IM_COL32(230, 110, 110, 255), IM_COL32(90, 200, 200, 255),
    IM_COL32(220, 210, 100, 255), IM_COL32(240, 140, 170, 255),
    IM_COL32(150, 150, 230, 255), IM_COL32(170, 200, 90, 255)
};
static const int FILE_COLOR_COUNT = 10;

static const ImU32 FREE_COLOR = IM_COL32(48, 53, 68, 255);
static const ImU32 DARK_TEXT  = IM_COL32(20, 24, 32, 255);

void GuiApp::applyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 8;
    style.ChildRounding = 8;
    style.FrameRounding = 6;
    style.PopupRounding = 8;
    style.GrabRounding = 6;
    style.ScrollbarRounding = 8;
    style.WindowPadding = ImVec2(12, 12);
    style.FramePadding = ImVec2(10, 6);
    style.ItemSpacing = ImVec2(8, 8);
    style.ChildBorderSize = 1;
    style.FrameBorderSize = 0;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]       = rgb(22, 25, 34);
    c[ImGuiCol_ChildBg]        = rgb(30, 34, 46);
    c[ImGuiCol_PopupBg]        = rgb(30, 34, 46);
    c[ImGuiCol_Border]         = rgb(50, 56, 74);
    c[ImGuiCol_Text]           = rgb(228, 232, 240);
    c[ImGuiCol_TextDisabled]   = rgb(130, 138, 156);
    c[ImGuiCol_FrameBg]        = rgb(40, 45, 60);
    c[ImGuiCol_FrameBgHovered] = rgb(50, 57, 76);
    c[ImGuiCol_FrameBgActive]  = rgb(56, 64, 86);
    c[ImGuiCol_Button]         = rgb(52, 60, 82);
    c[ImGuiCol_ButtonHovered]  = rgb(68, 80, 108);
    c[ImGuiCol_ButtonActive]   = rgb(82, 148, 226);
    c[ImGuiCol_Header]         = rgb(60, 100, 160, 140);
    c[ImGuiCol_HeaderHovered]  = rgb(70, 115, 185, 170);
    c[ImGuiCol_HeaderActive]   = rgb(82, 148, 226, 200);
    c[ImGuiCol_SliderGrab]     = ACCENT;
    c[ImGuiCol_SliderGrabActive] = rgb(110, 170, 240);
    c[ImGuiCol_PlotHistogram]  = ACCENT;
    c[ImGuiCol_Separator]      = rgb(50, 56, 74);
    c[ImGuiCol_TableHeaderBg]  = rgb(40, 45, 60);
    c[ImGuiCol_TableRowBgAlt]  = rgb(34, 38, 51);
    c[ImGuiCol_TableBorderStrong] = rgb(50, 56, 74);
    c[ImGuiCol_TableBorderLight]  = rgb(44, 50, 66);
    c[ImGuiCol_ModalWindowDimBg]  = rgb(0, 0, 0, 150);
}

// ---------------------------------------------------------------
// helpers
// ---------------------------------------------------------------

static std::string sizeText(int bytes) {
    char text[32];

    if (bytes < 1024) {
        std::snprintf(text, sizeof(text), "%d B", bytes);
    } else {
        std::snprintf(text, sizeof(text), "%.1f KB", bytes / 1024.0);
    }

    return text;
}

static std::string describe(AllocationStrategy strategy) {
    if (strategy == AllocationStrategy::CONTIGUOUS) {
        return "Contiguous: blocks sit side by side. Fast access, but free "
               "space gets split into small pieces.";
    }
    if (strategy == AllocationStrategy::LINKED) {
        return "Linked: every block points to the next one. Uses any free "
               "block, but reaching the end means following the chain.";
    }
    return "Indexed: one extra index block lists all blocks of the file. "
           "Direct access, costs one block per file.";
}

// small heading used on top of every panel
static void heading(const char* text) {
    ImGui::TextColored(ACCENT, "%s", text);
    ImGui::Separator();
}

int GuiApp::colorFor(const std::string& path) {
    auto it = fileColors.find(path);

    if (it == fileColors.end()) {
        int next = static_cast<int>(fileColors.size()) % FILE_COLOR_COUNT;
        it = fileColors.insert({path, next}).first;
    }

    return it->second;
}

void GuiApp::report(bool ok, const std::string& message) {
    log.push_back({ok, message});

    if (log.size() > 200) {
        log.erase(log.begin());
    }

    scrollLog = true;
}

void GuiApp::select(const std::string& name, bool isDirectory) {
    selected = name;
    selectedIsDirectory = isDirectory;
    renameTo = name;

    if (!isDirectory) {
        loadEditor();
    }
}

void GuiApp::clearSelection() {
    selected.clear();
    selectedIsDirectory = false;
    renameTo.clear();
    editorText.clear();
}

void GuiApp::loadEditor() {
    std::string message;

    if (!fs.readFile(selected, editorText, message)) {
        editorText.clear();
    }
}

// ---------------------------------------------------------------
// the whole screen
// ---------------------------------------------------------------

void GuiApp::draw(float width, float height) {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(width, height));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
                             ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin("main", nullptr, flags);

    drawHeader();

    float spacing = ImGui::GetStyle().ItemSpacing.x;
    float logHeight = 130;
    ImVec2 free = ImGui::GetContentRegionAvail();
    float panelHeight = free.y - logHeight - ImGui::GetStyle().ItemSpacing.y;
    float leftWidth = free.x * 0.26f;
    float rightWidth = free.x * 0.31f;
    float centerWidth = free.x - leftWidth - rightWidth - 2 * spacing;

    drawExplorer(leftWidth, panelHeight);
    ImGui::SameLine();
    drawDiskMap(centerWidth, panelHeight);
    ImGui::SameLine();
    drawDetails(rightWidth, panelHeight);

    drawLog(logHeight);
    drawComparePopup();

    ImGui::End();
}

void GuiApp::methodButton(const char* label, AllocationStrategy strategy) {
    bool active = fs.getAllocationStrategy() == strategy;

    if (active) {
        ImGui::PushStyleColor(ImGuiCol_Button, ACCENT);
    }

    if (ImGui::Button(label, ImVec2(110, 0))) {
        fs.setAllocationStrategy(strategy);
        report(true, "Allocation method changed to " +
                         AllocationManager::strategyName(strategy) + ".");
    }

    if (active) {
        ImGui::PopStyleColor();
    }

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", describe(strategy).c_str());
    }
}

void GuiApp::drawHeader() {
    ImGui::BeginChild("header", ImVec2(0, 78), ImGuiChildFlags_Borders);

    // left side: title and a sentence about the chosen method
    if (titleFont) {
        ImGui::PushFont(titleFont);
    }
    ImGui::Text("File System Simulator");
    if (titleFont) {
        ImGui::PopFont();
    }
    ImGui::TextDisabled("%s",
                        describe(fs.getAllocationStrategy()).c_str());

    // right side: method buttons
    float groupWidth = 3 * 110 + 2 * 8 + 8 + 130;
    float x = ImGui::GetWindowWidth() - groupWidth - 14;

    ImGui::SetCursorPos(ImVec2(x, 10));
    ImGui::TextDisabled("Allocation method used for new writes");

    ImGui::SetCursorPos(ImVec2(x, 36));
    methodButton("Contiguous", AllocationStrategy::CONTIGUOUS);
    ImGui::SameLine();
    methodButton("Linked", AllocationStrategy::LINKED);
    ImGui::SameLine();
    methodButton("Indexed", AllocationStrategy::INDEXED);
    ImGui::SameLine();

    if (ImGui::Button("Load demo data", ImVec2(130, 0))) {
        loadDemoData();
    }

    ImGui::EndChild();
}

// ---------------------------------------------------------------
// left panel: files and folders
// ---------------------------------------------------------------

void GuiApp::drawExplorer(float width, float height) {
    ImGui::BeginChild("explorer", ImVec2(width, height),
                      ImGuiChildFlags_Borders);
    std::string message;

    heading("EXPLORER");

    // current folder and the "up" button
    bool atRoot = fs.currentDirectory() == "/";

    if (atRoot) {
        ImGui::BeginDisabled();
    }
    if (ImGui::Button("Up")) {
        fs.changeDirectory("..", message);
        clearSelection();
    }
    if (atRoot) {
        ImGui::EndDisabled();
    }
    ImGui::SameLine();
    ImGui::TextColored(YELLOW, "%s", fs.currentDirectory().c_str());

    // list of folders and files
    float listHeight = ImGui::GetContentRegionAvail().y - 150;
    ImGui::BeginChild("list", ImVec2(0, listHeight), ImGuiChildFlags_Borders);

    for (const std::string& name : fs.listDirectories()) {
        bool isSelected = selectedIsDirectory && selected == name;

        ImGui::PushStyleColor(ImGuiCol_Text, YELLOW);
        bool clicked = ImGui::Selectable(("[DIR]  " + name).c_str(),
                                         isSelected,
                                         ImGuiSelectableFlags_AllowDoubleClick);
        ImGui::PopStyleColor();

        if (clicked) {
            if (ImGui::IsMouseDoubleClicked(0)) {
                fs.changeDirectory(name, message);   // open the folder
                clearSelection();
                break;
            }
            select(name, true);
        }
    }

    for (const std::string& name : fs.listFiles()) {
        bool isSelected = !selectedIsDirectory && selected == name;

        FileInfo info;
        fs.getFileInfo(name, info);

        if (ImGui::Selectable(("      " + name).c_str(), isSelected)) {
            select(name, false);
        }

        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 40);
        ImGui::TextDisabled("%s", sizeText(info.size).c_str());
    }

    if (fs.listDirectories().empty() && fs.listFiles().empty()) {
        ImGui::TextDisabled("This folder is empty.");
    }

    ImGui::EndChild();

    // create new things
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##new", "name for new file or folder",
                             &newName);

    float half = (ImGui::GetContentRegionAvail().x - 8) / 2;

    if (ImGui::Button("New File", ImVec2(half, 0))) {
        bool ok = fs.createFile(newName, message);
        report(ok, message);

        if (ok) {
            select(newName, false);
            newName.clear();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("New Folder", ImVec2(half, 0))) {
        bool ok = fs.createDirectory(newName, message);
        report(ok, message);

        if (ok) {
            newName.clear();
        }
    }

    // rename and delete work on the selected item
    bool nothing = selected.empty();

    if (nothing) {
        ImGui::BeginDisabled();
    }

    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 80);
    ImGui::InputText("##rename", &renameTo);
    ImGui::SameLine();
    if (ImGui::Button("Rename", ImVec2(72, 0))) {
        if (selectedIsDirectory) {
            report(false, "Renaming folders is not supported.");
        } else {
            bool ok = fs.renameFile(selected, renameTo, message);
            report(ok, message);

            if (ok) {
                selected = renameTo;
            }
        }
    }

    ImGui::PushStyleColor(ImGuiCol_Button, rgb(150, 55, 60));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgb(190, 70, 75));
    if (ImGui::Button("Delete selected", ImVec2(-1, 0))) {
        bool ok = selectedIsDirectory ? fs.removeDirectory(selected, message)
                                      : fs.deleteFile(selected, message);
        report(ok, message);

        if (ok) {
            clearSelection();
        }
    }
    ImGui::PopStyleColor(2);

    if (nothing) {
        ImGui::EndDisabled();
    }

    ImGui::EndChild();
}

// ---------------------------------------------------------------
// middle panel: the disk
// ---------------------------------------------------------------

void GuiApp::drawDiskGrid(float cell) {
    ImDrawList* canvas = ImGui::GetWindowDrawList();
    ImVec2 origin = ImGui::GetCursorScreenPos();
    const int columns = 10;

    std::vector<BlockOwner> blockMap = fs.getBlockMap();

    // blocks of the selected file get a white outline
    FileInfo selectedInfo;
    std::set<int> selectedBlocks;
    bool hasSelectedFile = !selected.empty() && !selectedIsDirectory &&
                           fs.getFileInfo(selected, selectedInfo);

    if (hasSelectedFile) {
        selectedBlocks.insert(selectedInfo.dataBlocks.begin(),
                              selectedInfo.dataBlocks.end());
        if (selectedInfo.indexBlock != -1) {
            selectedBlocks.insert(selectedInfo.indexBlock);
        }
    }

    auto centerOf = [&](int block) {
        return ImVec2(origin.x + (block % columns + 0.5f) * cell,
                      origin.y + (block / columns + 0.5f) * cell);
    };

    // lines showing how the selected file is connected (under the blocks)
    if (hasSelectedFile) {
        const std::vector<int>& blocks = selectedInfo.dataBlocks;
        ImU32 line = IM_COL32(255, 255, 255, 200);

        if (selectedInfo.strategy == AllocationStrategy::LINKED) {
            for (std::size_t i = 0; i + 1 < blocks.size(); i++) {
                canvas->AddLine(centerOf(blocks[i]), centerOf(blocks[i + 1]),
                                line, 2);
                canvas->AddCircleFilled(centerOf(blocks[i + 1]), 4, line);
            }
        } else if (selectedInfo.strategy == AllocationStrategy::INDEXED) {
            for (int block : blocks) {
                canvas->AddLine(centerOf(selectedInfo.indexBlock),
                                centerOf(block), IM_COL32(255, 255, 255, 110),
                                1.5f);
            }
        }
    }

    // draw every block
    for (int block = 0; block < Disk::TOTAL_BLOCKS; block++) {
        ImVec2 topLeft(origin.x + (block % columns) * cell + 2,
                       origin.y + (block / columns) * cell + 2);
        ImVec2 bottomRight(topLeft.x + cell - 4, topLeft.y + cell - 4);

        const BlockOwner& owner = blockMap[block];
        bool used = !owner.path.empty();
        ImU32 color = used ? FILE_COLORS[colorFor(owner.path)] : FREE_COLOR;

        canvas->AddRectFilled(topLeft, bottomRight, color, 6);

        if (owner.isIndexBlock) {
            // index blocks get a dark square inside, with the letter I
            ImVec2 inner(topLeft.x + 5, topLeft.y + 5);
            ImVec2 innerEnd(bottomRight.x - 5, bottomRight.y - 5);
            canvas->AddRectFilled(inner, innerEnd, IM_COL32(20, 24, 32, 150), 4);
        }
    }

    // outline and number of every block (drawn last, so lines stay underneath)
    for (int block = 0; block < Disk::TOTAL_BLOCKS; block++) {
        ImVec2 topLeft(origin.x + (block % columns) * cell + 2,
                       origin.y + (block / columns) * cell + 2);
        ImVec2 bottomRight(topLeft.x + cell - 4, topLeft.y + cell - 4);

        const BlockOwner& owner = blockMap[block];
        bool used = !owner.path.empty();

        if (selectedBlocks.count(block)) {
            canvas->AddRect(topLeft, bottomRight, IM_COL32(255, 255, 255, 255),
                            6, 0, 2.5f);
        }

        char number[8];
        std::snprintf(number, sizeof(number), "%d", block);
        ImVec2 textSize = ImGui::CalcTextSize(number);
        ImVec2 textPos((topLeft.x + bottomRight.x - textSize.x) / 2,
                       (topLeft.y + bottomRight.y - textSize.y) / 2);
        ImU32 textColor = owner.isIndexBlock ? IM_COL32(240, 244, 250, 255)
                          : used             ? DARK_TEXT
                                             : IM_COL32(115, 124, 145, 255);
        canvas->AddText(textPos, textColor, number);
    }

    // tooltip when the mouse is over a block
    ImVec2 mouse = ImGui::GetMousePos();
    int col = static_cast<int>((mouse.x - origin.x) / cell);
    int row = static_cast<int>((mouse.y - origin.y) / cell);
    bool inside = mouse.x >= origin.x && mouse.y >= origin.y &&
                  col < columns && row < Disk::TOTAL_BLOCKS / columns;

    if (inside && ImGui::IsWindowHovered()) {
        int block = row * columns + col;
        const BlockOwner& owner = blockMap[block];

        ImGui::BeginTooltip();
        ImGui::Text("Block %d", block);

        if (owner.path.empty()) {
            ImGui::TextColored(GREEN, "Free");
        } else {
            ImGui::Text("%s", owner.path.c_str());
            ImGui::TextDisabled(owner.isIndexBlock ? "Index block"
                                                   : "Data block");
        }
        ImGui::EndTooltip();
    }

    ImGui::Dummy(ImVec2(cell * columns, cell * (Disk::TOTAL_BLOCKS / columns)));
}

void GuiApp::drawLegend() {
    ImDrawList* canvas = ImGui::GetWindowDrawList();
    float box = 14;

    auto item = [&](ImU32 color, bool outline, bool indexLook,
                    const char* text) {
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 q(p.x + box, p.y + box);
        ImVec2 start(p.x, p.y + 2);
        ImVec2 end(q.x, q.y + 2);

        if (outline) {
            canvas->AddRect(start, end, color, 3, 0, 2);
        } else {
            canvas->AddRectFilled(start, end, color, 3);
        }
        if (indexLook) {
            canvas->AddRectFilled(ImVec2(start.x + 3, start.y + 3),
                                  ImVec2(end.x - 3, end.y - 3),
                                  IM_COL32(20, 24, 32, 170), 2);
        }

        ImGui::Dummy(ImVec2(box, box));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", text);
        ImGui::SameLine(0, 16);
    };

    item(FREE_COLOR, false, false, "Free");
    item(FILE_COLORS[0], false, false, "Data block");
    item(FILE_COLORS[0], false, true, "Index block");
    item(IM_COL32(255, 255, 255, 255), true, false, "Selected file");
    ImGui::NewLine();

    // which color belongs to which file
    std::vector<BlockOwner> blockMap = fs.getBlockMap();
    std::vector<std::string> names;

    for (const BlockOwner& owner : blockMap) {
        if (!owner.path.empty() &&
            std::find(names.begin(), names.end(), owner.path) == names.end()) {
            names.push_back(owner.path);
        }
    }

    float right = ImGui::GetWindowPos().x + ImGui::GetWindowWidth() -
                  ImGui::GetStyle().WindowPadding.x;

    for (std::size_t i = 0; i < names.size(); i++) {
        float itemWidth = ImGui::CalcTextSize(names[i].c_str()).x + 30;

        if (i > 0) {
            if (ImGui::GetItemRectMax().x + itemWidth < right) {
                ImGui::SameLine(0, 14);
            }
        }

        ImVec2 p = ImGui::GetCursorScreenPos();
        canvas->AddCircleFilled(ImVec2(p.x + 6, p.y + 10), 6,
                                FILE_COLORS[colorFor(names[i])]);
        ImGui::Dummy(ImVec2(14, 20));
        ImGui::SameLine();
        ImGui::Text("%s", names[i].c_str());
    }
}

void GuiApp::drawStats() {
    int total = Disk::TOTAL_BLOCKS;
    int used = fs.getUsedBlocks();
    int freeBlocks = fs.getFreeBlocks();
    int largest = fs.getLargestFreeRun();

    char overlay[64];
    std::snprintf(overlay, sizeof(overlay), "%d / %d blocks used  (%d%%)",
                  used, total, used * 100 / total);
    ImGui::ProgressBar(static_cast<float>(used) / total, ImVec2(-1, 22),
                       overlay);

    ImGui::Text("Free blocks: %d", freeBlocks);
    ImGui::SameLine(0, 24);
    ImGui::Text("Largest free run: %d", largest);
    ImGui::SameLine(0, 24);
    ImGui::Text("Block size: %d B", Disk::BLOCK_SIZE);

    if (freeBlocks > 0 && largest < freeBlocks) {
        ImGui::TextColored(YELLOW,
                           "Free space is split into pieces (fragmentation).");
    }
}

void GuiApp::drawDiskMap(float width, float height) {
    ImGui::BeginChild("disk", ImVec2(width, height), ImGuiChildFlags_Borders);

    heading("VIRTUAL DISK  (100 blocks, 512 bytes each)");

    // the grid takes the space that is left after legend and statistics
    ImVec2 free = ImGui::GetContentRegionAvail();
    float cell = std::min((free.x - 4) / 10.0f, (free.y - 175) / 10.0f);
    cell = std::max(cell, 26.0f);

    float offset = (free.x - cell * 10) / 2;
    if (offset > 0) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);
    }
    drawDiskGrid(cell);

    ImGui::Spacing();
    drawLegend();

    ImGui::Separator();
    drawStats();

    if (ImGui::Button("Compare allocation methods")) {
        compareRows = runComparison();
        openCompare = true;
    }

    ImGui::EndChild();
}

// ---------------------------------------------------------------
// right panel: details and editor
// ---------------------------------------------------------------

void GuiApp::drawDetails(float width, float height) {
    ImGui::BeginChild("details", ImVec2(width, height),
                      ImGuiChildFlags_Borders);
    std::string message;

    heading("DETAILS");

    FileInfo info;
    bool fileSelected = !selected.empty() && !selectedIsDirectory &&
                        fs.getFileInfo(selected, info);

    if (selected.empty() || (!selectedIsDirectory && !fileSelected)) {
        ImGui::TextDisabled("Select a file or folder in the explorer.");
        ImGui::TextDisabled("Double-click a folder to open it.");
        ImGui::EndChild();
        return;
    }

    if (selectedIsDirectory) {
        ImGui::Text("Folder: %s", selected.c_str());
        ImGui::TextDisabled("Double-click it in the explorer to open it.");
        ImGui::EndChild();
        return;
    }

    // ----- information about the file -----
    ImGui::Text("%s", selected.c_str());
    ImGui::TextDisabled("Size: %s", sizeText(info.size).c_str());
    ImGui::TextDisabled("Method: %s",
                        AllocationManager::strategyName(info.strategy).c_str());

    if (info.indexBlock != -1) {
        ImGui::TextDisabled("Index block: %d", info.indexBlock);
    }

    std::string blocks;
    std::string separator =
        info.strategy == AllocationStrategy::LINKED ? " -> " : ", ";

    for (std::size_t i = 0; i < info.dataBlocks.size(); i++) {
        blocks += (i ? separator : "") + std::to_string(info.dataBlocks[i]);
    }

    ImGui::TextDisabled("Data blocks (%d):",
                        static_cast<int>(info.dataBlocks.size()));
    if (blocks.empty()) {
        blocks = "none (file is empty)";
    }
    ImGui::TextWrapped("%s", blocks.c_str());

    ImGui::Separator();

    // ----- editor -----
    ImGui::TextColored(ACCENT, "Content");
    float editorHeight = ImGui::GetContentRegionAvail().y - 130;
    ImGui::InputTextMultiline("##editor", &editorText,
                              ImVec2(-1, std::max(editorHeight, 60.0f)));

    float half = (ImGui::GetContentRegionAvail().x - 8) / 2;

    if (ImGui::Button("Save to disk", ImVec2(half, 0))) {
        bool ok = fs.writeFile(selected, editorText, message);
        report(ok, message);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reload", ImVec2(half, 0))) {
        loadEditor();
        report(true, "Content read from disk.");
    }

    // ----- big test files -----
    ImGui::Spacing();
    ImGui::TextDisabled("Write test data to see many blocks in use:");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 150);
    ImGui::SliderInt("##blocks", &testBlocks, 1, 100, "%d blocks");
    ImGui::SameLine();
    if (ImGui::Button("Write test data", ImVec2(-1, 0))) {
        std::string data(testBlocks * Disk::BLOCK_SIZE, 'A');
        bool ok = fs.writeFile(selected, data, message);
        report(ok, message);

        if (ok) {
            loadEditor();
        }
    }

    ImGui::EndChild();
}

// ---------------------------------------------------------------
// bottom: log
// ---------------------------------------------------------------

void GuiApp::drawLog(float height) {
    ImGui::BeginChild("log", ImVec2(0, height), ImGuiChildFlags_Borders);

    ImGui::TextColored(ACCENT, "ACTIVITY LOG");
    ImGui::SameLine(ImGui::GetWindowWidth() - 90);
    if (ImGui::SmallButton("Clear")) {
        log.clear();
    }
    ImGui::Separator();

    ImGui::BeginChild("logtext");

    if (log.empty()) {
        ImGui::TextDisabled("Nothing yet. Create a file to begin.");
    }

    for (const LogEntry& entry : log) {
        ImGui::TextColored(entry.ok ? GREEN : RED, "%s  %s",
                           entry.ok ? "OK  " : "ERR ", entry.text.c_str());
    }

    if (scrollLog) {
        ImGui::SetScrollHereY(1.0f);
        scrollLog = false;
    }

    ImGui::EndChild();
    ImGui::EndChild();
}

// ---------------------------------------------------------------
// compare window
// ---------------------------------------------------------------

void GuiApp::drawComparePopup() {
    const char* title = "Compare allocation methods";

    if (openCompare) {
        ImGui::OpenPopup(title);
        openCompare = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(680, 0));

    if (!ImGui::BeginPopupModal(title, nullptr,
                                ImGuiWindowFlags_NoResize)) {
        return;
    }

    ImGui::TextWrapped("Same test for each method: create 10 files of 9 "
                       "blocks, delete every second file, then write one "
                       "file of 25 blocks.");
    ImGui::Spacing();

    if (ImGui::BeginTable("compare", 5,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Method");
        ImGui::TableSetupColumn("Free blocks");
        ImGui::TableSetupColumn("Largest free run");
        ImGui::TableSetupColumn("25-block file");
        ImGui::TableSetupColumn("Reads to last block");
        ImGui::TableHeadersRow();

        for (const CompareRow& row : compareRows) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%s",
                        AllocationManager::strategyName(row.strategy).c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%d", row.freeBefore);
            ImGui::TableNextColumn();
            ImGui::Text("%d", row.largestRun);
            ImGui::TableNextColumn();
            ImGui::TextColored(row.stored ? GREEN : RED,
                               row.stored ? "Stored" : "Failed");
            ImGui::TableNextColumn();
            if (row.stored) {
                ImGui::Text("%d", row.reads);
            } else {
                ImGui::TextDisabled("-");
            }
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::TextWrapped(
        "Contiguous fails because the free blocks are not side by side "
        "(external fragmentation). Linked and indexed can use any free "
        "block. Linked needs one disk read per block to reach the end, "
        "indexed needs only the index block plus the data block. Indexed "
        "pays with one extra block per file.");
    ImGui::Spacing();

    if (ImGui::Button("Close", ImVec2(120, 0))) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

// ---------------------------------------------------------------
// demo data
// ---------------------------------------------------------------

void GuiApp::loadDemoData() {
    std::string message;
    bool ok = true;

    auto makeFile = [&](const std::string& name, const std::string& text) {
        ok = fs.createFile(name, message) && ok;
        ok = fs.writeFile(name, text, message) && ok;
    };
    auto blocksOfText = [](int blocks) {
        return std::string(blocks * Disk::BLOCK_SIZE - 20, 'x');
    };

    ok = fs.createDirectory("docs", message) && ok;
    ok = fs.createDirectory("images", message) && ok;

    // three contiguous files, then delete the middle one to leave a hole
    fs.setAllocationStrategy(AllocationStrategy::CONTIGUOUS);
    makeFile("a.txt", blocksOfText(4));
    makeFile("b.txt", blocksOfText(3));
    makeFile("c.txt", blocksOfText(5));
    ok = fs.deleteFile("b.txt", message) && ok;

    // a linked file that has to jump over the hole
    fs.setAllocationStrategy(AllocationStrategy::LINKED);
    makeFile("linked.txt", blocksOfText(6));

    // an indexed file
    fs.setAllocationStrategy(AllocationStrategy::INDEXED);
    makeFile("indexed.txt", blocksOfText(4));

    makeFile("hello.txt", "Hello from the File System Simulator!");

    fs.setAllocationStrategy(AllocationStrategy::CONTIGUOUS);

    if (ok) {
        report(true, "Demo data loaded: a.txt, c.txt (contiguous), "
                     "linked.txt, indexed.txt, hello.txt.");
    } else {
        report(false, "Demo data could not be fully loaded "
                      "(files may already exist).");
    }
}
