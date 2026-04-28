// core.hpp: Minimal header for WarPlan — WHY: Keeps structure, optional for expansion, teaches header files
// Empty for now — everything in warplan.cpp for minimalism, teaches single-file apps
void ensure_docs_directory();

// get_current_date: Returns current date as YYYY-MM-DD
// WHY: Portable date formatting with std::chrono, zero-deps, teaches time manipulation
// RETURNS: e.g., "2026-04-27"
std::string get_current_date();

// get_docs_path: Returns path to dated auto-save file
// WHY: Date-based for natural collections (like weekly journals), Dropbox/AppImage-proof relative path
// RETURNS: "./Docs/WarPlan_YYYY-MM-DD.html" — relative to executable
std::string get_docs_path();

// load_from_html: Loads task tree from flat HTML file
// WHY: Flat HTML as "wire format" — human-readable, Monastery-compatible, no DB deps, teaches file parsing
// PARAMS: filename (path to HTML), root (Task to populate)
// RETURNS: bool success — teaches error handling
bool load_from_html(const std::string& filename, Task& root);

// save_to_html: Saves task tree to flat HTML file
// WHY: Mirrors load, writes clean nested <ul><li> — teaches string streams, HTML generation
// PARAMS: filename, root (const for read-only)
// RETURNS: bool success
bool save_to_html(const std::string& filename, const Task& root);

// add_task: Adds a new child task to a parent
// WHY: Helper for CLI/TUI, teaches tree manipulation, parameter defaults
// PARAMS: parent (mutable), title, bullet, status, due (optional), desc, tags
void add_task(Task& parent, const std::string& title, std::string bullet = "•", const std::string& status = "todo",
              std::time_t due = 0, const std::string& desc = "", const std::vector<std::string>& tags = {});

// print_tree: Recursive debug print of the task tree
// WHY: Helper for development, teaches recursion on trees, depth-first traversal
// PARAMS: root (const), depth (for indentation)
void print_tree(const Task& root, int depth = 0);

// trim: Remove leading/trailing whitespace
// WHY: Robust string handling, teaches std::string::find_first_not_of, prevents parsing errors
// RETURNS: Trimmed string
std::string trim(const std::string& str);

// open_in_browser: Open HTML file in default browser
// WHY: Zero-dep GUI like Shoin/Monastery, teaches system() for shell integration, xdg-open for portability
// PARAMS: filename (path to HTML)
void open_in_browser(const std::string& filename);

// get_terminal_size: Get real terminal rows/cols with ioctl
// WHY: ioctl(TIOCGWINSZ) gives accurate size, teaches Linux syscalls, zero deps
// PARAMS: rows, cols (output)
void get_terminal_size(int& rows, int& cols);

// print_at: Position and print text with ANSI — WHY: Owns the screen canvas, teaches escape sequences
// PARAMS: row, col (1-based), text
void print_at(int row, int col, const std::string& text);

// rapid_log_parse_and_add: Parses rapid-log string and adds task
// WHY: Lightweight CLI input parsing, teaches string manipulation, regex-free for zero-deps
// PARAMS: input (e.g., "• title !due:2026-05-15 #tag1,tag2"), root (to add to)
void rapid_log_parse_and_add(const std::string& input, Task& root);

// delete_task: Deletes task by flat index (1-based for TUI)
// WHY: Flat traversal for fast TUI interaction, teaches tree walking + vector erase
// PARAMS: root (mutable), index (1-based task number)
void delete_task(Task& root, size_t index);

// edit_task_title: Edits title of task by flat index
// WHY: Mirrors delete_task, teaches in-place modification
// PARAMS: root (mutable), index (1-based), new_title
void edit_task_title(Task& root, size_t index, const std::string& new_title);

// print_tree_ansi: Helper for numbered tree display in TUI
// WHY: Outputs indented "N. bullet title" for each task, teaches recursive display with depth
// PARAMS: root (const), current_row (for ANSI positioning), index (starts at 1, increments), depth (for indentation)
void print_tree_ansi(const Task& root, int& current_row, size_t& index, int depth = 0);

// add_subtask: Adds sub-task under parent by flat index
// WHY: Parses rapid-log input, adds as child to specified parent, teaches recursive tree mutation
// PARAMS: root, parent_index (1-based), input (rapid-log string)
void add_subtask(Task& root, size_t parent_index, const std::string& input);

// print_task_summary: Clean plain-text summary for launcher
// WHY: Prints numbered indented tasks to terminal, teaches recursive display without UI deps
// PARAMS: task (const), index (ref for numbering), depth (for indentation)
void print_task_summary(const Task& task, size_t& index, int depth = 0);