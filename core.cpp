#include "core.hpp"  // Include our header — WHY: Brings in declarations, teaches #include mechanics
#include <sstream>   // For std::stringstream — builds HTML strings, teaches stream composition
#include <algorithm> // For std::find — parses tags, teaches algorithms
#include <iomanip>   // For std::get_time — parses dates, teaches time formatting
#include <climits>   // For PATH_MAX — teaches system limits
#include <functional> // For std::function — teaches functional programming

// WHY core.cpp: Implements Core logic — storage, tree ops, no UI. Portable, teaches file I/O, recursion, RAII.

// trim: Remove leading/trailing whitespace — WHY: Robust parsing, teaches std::string manipulation
std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r\f\v");  // Find first non-whitespace — WHY: Handles all whitespace types
    if (start == std::string::npos) return "";  // All whitespace — WHY: Edge case
    size_t end = str.find_last_not_of(" \t\n\r\f\v");  // Find last non-whitespace
    return str.substr(start, end - start + 1);  // Extract trimmed — WHY: Inclusive end
}

// open_in_browser: Open HTML in default browser — WHY: Zero-dep GUI, teaches system() for shell commands
void open_in_browser(const std::string& filename) {
    std::string cmd = "xdg-open " + filename;  // xdg-open for Linux portability — WHY: Standard way to open files
    (void)system(cmd.c_str());  // Execute command — WHY: (void) silences -Wunused-result, teaches return-value discipline
}

// get_terminal_size: Get real terminal dimensions — WHY: ioctl gives accurate size, teaches syscalls
void get_terminal_size(int& rows, int& cols) {
    struct winsize ws;  // winsize struct from <sys/ioctl.h> — WHY: Standard Linux terminal info
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);  // ioctl syscall — WHY: Gets window size, zero deps
    rows = ws.ws_row;  // Rows — WHY: Real terminal height
    cols = ws.ws_col;  // Cols — WHY: Real terminal width
}

// print_at: Position and print text with ANSI — WHY: Owns the screen canvas, teaches escape sequences
void print_at(int row, int col, const std::string& text) {
    std::cout << "\033[" << row << ";" << col << "H" << text;  // Position + print — WHY: Direct terminal control
}

// ensure_docs_directory: Creates ./Docs/ relative to executable if missing
// WHY: Binary self-contains for AppImage/Dropbox — no external setup, teaches portable filesystem
void ensure_docs_directory() {
    std::filesystem::path docs_dir = std::filesystem::path(get_docs_path()).parent_path();  // Get ./Docs/ path — WHY: parent_path of file
    std::filesystem::create_directories(docs_dir);  // Create if missing — WHY: C++17 filesystem, RAII-safe
}

// get_current_date: Returns current date as YYYY-MM-DD
// WHY: std::chrono for portable time, teaches system_clock and put_time, zero-deps
std::string get_current_date() {
    auto now = std::chrono::system_clock::now();  // Current time — WHY: system_clock is wall time
    auto time_t_now = std::chrono::system_clock::to_time_t(now);  // Convert to time_t — WHY: For tm
    std::tm tm_now = *std::localtime(&time_t_now);  // Local time — WHY: std::localtime, teaches timezone
    std::ostringstream oss;  // String stream for formatting — WHY: ostringstream for output
    oss << std::put_time(&tm_now, "%Y-%m-%d");  // Format YYYY-MM-DD — WHY: std::put_time, teaches format strings
    return oss.str();  // Return formatted string
}

// get_docs_path: Returns path to dated auto-save file
// WHY: Date-based filenames match bullet-journal habit (one file per day), relocatable
std::string get_docs_path() {
    char exe_path[PATH_MAX];  // Buffer for executable path — WHY: PATH_MAX is system limit
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);  // Get exe path — WHY: /proc/self/exe is Linux-specific but portable
    if (len == -1) return "./Docs/WarPlan_" + get_current_date() + ".html";  // Fallback — WHY: Error handling
    exe_path[len] = '\0';  // Null-terminate — WHY: C-string safety
    std::filesystem::path exe_dir = std::filesystem::path(exe_path).parent_path();  // Get dir — WHY: parent_path
    std::filesystem::path docs_path = exe_dir / "Docs" / ("WarPlan_" + get_current_date() + ".html");  // Build dated path — WHY: / operator for paths
    return docs_path.string();  // Return string — WHY: std::string from path
}

// Helper: Recursive function to save a task subtree to HTML string with indentation
// WHY: Recursion walks the tree, indentation for readability, teaches string building
// PARAMS: task (const ref), depth (for indentation)
// RETURNS: HTML string for this subtree
std::string save_task_to_html(const Task& task, int depth = 0) {
    std::stringstream ss;  // String stream builds HTML — WHY: Efficient concatenation
    std::string indent(depth * 2, ' ');  // Indentation — WHY: 2 spaces per depth for readability
    std::string status_class = (task.status == "done") ? "status-done" : "status-todo";  // Class for styling
    std::string status_text = (task.status == "done") ? "Done" : "Todo";  // Button text
    ss << indent << "<li class=\"task " << status_class << "\" data-status=\"" << task.status << "\"";  // Start <li> with status class
    if (task.due != 0) ss << " data-due=\"" << task.due << "\"";  // Due date if set
    if (!task.tags.empty()) {
        ss << " data-tags=\"";
        for (size_t i = 0; i < task.tags.size(); ++i) {  // Loop tags
            ss << task.tags[i];
            if (i < task.tags.size() - 1) ss << ",";
        }
        ss << "\"";
    }
    ss << ">";  // Close opening tag
    ss << "<button class=\"status-btn bg-yellow-200 px-2 py-1 mr-2\">" << status_text << "</button>";  // Status toggle button
    ss << "<span class=\"task-title\">" << task.bullet << " " << task.title << "</span>";  // Editable title span
    ss << " <button class=\"add-sub-btn bg-green-200 px-2 py-1 mr-2\">+</button>";  // Add sub-task button
    ss << "<button class=\"delete-btn bg-red-200 px-2 py-1\">x</button>";  // Delete button
    ss << "</li>\n";  // Close <li>
    if (!task.children.empty()) {
        ss << indent << "<ul>\n";  // Start nested list
        for (const auto& child : task.children) {  // Range-for on unique_ptr vector
            ss << save_task_to_html(*child, depth + 1);  // Recurse with increased depth
        }
        ss << indent << "</ul>\n";  // Close list
    }
    return ss.str();  // Return built string
}

// save_to_html: Public function to save entire tree to rich interactive HTML file
// WHY: Generates full HTML page with Tailwind CSS + JS editor, Monastery-compatible underneath, teaches embedded web tech
bool save_to_html(const std::string& filename, const Task& root) {
    std::ofstream file(filename);  // Open file for writing — WHY: std::ofstream, RAII
    if (!file) return false;       // Check open failed
    // Full HTML document with embedded Tailwind + JS — WHY: Self-contained, no server, teaches modern web integration
    file << R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>WarPlan Tasks</title>
    <script src="https://cdn.tailwindcss.com"></script>
    <style>
        .task { margin-left: 20px; }
        .collapsed > ul { display: none; }
        .status-todo { background-color: #fef3c7; }
        .status-done { background-color: #d1fae5; }
    </style>
</head>
<body class="bg-gray-50 p-6">
    <div class="max-w-4xl mx-auto">
        <h1 class="text-3xl font-bold text-gray-800 mb-6">WarPlan Tasks</h1>
        <div id="tasks" class="space-y-2">
)HTML";
    // Insert the nested ul structure — WHY: Keeps Monastery compatibility
    file << "<ul>\n" << save_task_to_html(root, 1) << "</ul>\n";
    file << R"HTML(
        </div>
        <button id="saveBtn" class="mt-6 bg-blue-500 hover:bg-blue-700 text-white font-bold py-2 px-4 rounded">Save to File</button>
    </div>
    <script>
        // JS for interactive editing — WHY: Teaches DOM manipulation, event handling, modern JS
        document.addEventListener('DOMContentLoaded', function() {
            // Make titles editable — WHY: Inline editing for speed
            document.querySelectorAll('.task-title').forEach(title => {
                title.addEventListener('dblclick', function() {
                    const input = document.createElement('input');
                    input.value = this.textContent;
                    input.className = 'border p-1';
                    this.replaceWith(input);
                    input.focus();
                    input.addEventListener('blur', () => {
                        const span = document.createElement('span');
                        span.className = 'task-title';
                        span.textContent = input.value;
                        input.replaceWith(span);
                    });
                });
            });

            // Toggle status — WHY: Click to mark done/todo
            document.querySelectorAll('.status-btn').forEach(btn => {
                btn.addEventListener('click', function() {
                    const li = this.closest('li');
                    li.classList.toggle('status-todo');
                    li.classList.toggle('status-done');
                    this.textContent = li.classList.contains('status-done') ? 'Done' : 'Todo';
                });
            });

            // Add sub-task — WHY: Dynamic tree building
            document.querySelectorAll('.add-sub-btn').forEach(btn => {
                btn.addEventListener('click', function() {
                    const li = this.closest('li');
                    const ul = li.querySelector('ul') || document.createElement('ul');
                    if (!li.contains(ul)) li.appendChild(ul);
                    const newLi = document.createElement('li');
                    newLi.className = 'task status-todo';
                    newLi.innerHTML = '<button class="status-btn bg-yellow-200 px-2 py-1 mr-2">Todo</button><span class="task-title">New Sub-task</span> <button class="add-sub-btn bg-green-200 px-2 py-1 mr-2">+</button> <button class="delete-btn bg-red-200 px-2 py-1">x</button>';
                    ul.appendChild(newLi);
                });
            });

            // Delete task — WHY: Remove from DOM
            document.querySelectorAll('.delete-btn').forEach(btn => {
                btn.addEventListener('click', function() {
                    this.closest('li').remove();
                });
            });

            // Toggle collapse — WHY: Hide/show sub-tasks
            document.querySelectorAll('.task-title').forEach(title => {
                title.addEventListener('click', function() {
                    const li = this.closest('li');
                    li.classList.toggle('collapsed');
                });
            });

            // Save to file — WHY: Download updated HTML
            document.getElementById('saveBtn').addEventListener('click', function() {
                const html = document.documentElement.outerHTML;
                const blob = new Blob([html], { type: 'text/html' });
                const url = URL.createObjectURL(blob);
                const a = document.createElement('a');
                a.href = url;
                a.download = 'WarPlan_Updated.html';
                a.click();
                URL.revokeObjectURL(url);
            });
        });
    </script>
</body>
</html>
)HTML";
    return true;  // Success
}

// Helper: Parses data- attributes from <li> line
// WHY: Simple string parsing, no XML lib — teaches string manipulation, zero-deps
// PARAMS: line (e.g., <li class="task" data-status="todo">), task (to populate)
// RETURNS: void, modifies task
void parse_li_attributes(const std::string& line, Task& task) {
    // Find data-status — WHY: std::string::find, teaches substring search
    size_t status_pos = line.find("data-status=\"");
    if (status_pos != std::string::npos) {
        size_t start = status_pos + 13;  // After "data-status=\""
        size_t end = line.find("\"", start);
        if (end != std::string::npos) task.status = line.substr(start, end - start);
    }
    // Similar for data-due — WHY: std::stoll converts string to time_t, teaches conversions
    size_t due_pos = line.find("data-due=\"");
    if (due_pos != std::string::npos) {
        size_t start = due_pos + 10;
        size_t end = line.find("\"", start);
        if (end != std::string::npos) task.due = std::stoll(line.substr(start, end - start));
    }
    // data-tags — WHY: Split by comma, teaches tokenization
    size_t tags_pos = line.find("data-tags=\"");
    if (tags_pos != std::string::npos) {
        size_t start = tags_pos + 11;
        size_t end = line.find("\"", start);
        if (end != std::string::npos) {
            std::string tags_str = line.substr(start, end - start);
            std::stringstream ss(tags_str);
            std::string tag;
            while (std::getline(ss, tag, ',')) {  // Split by comma — WHY: std::getline with delimiter
                task.tags.push_back(tag);
            }
        }
    }
}

// Helper: Recursive load from HTML lines with depth tracking
// WHY: Recursion rebuilds tree, tracks depth via <ul> count, teaches parsing
// PARAMS: lines (vector of HTML lines), index (current line), depth (current nesting)
// RETURNS: unique_ptr<Task> or nullptr
std::unique_ptr<Task> load_task_from_html(const std::vector<std::string>& lines, size_t& index, int depth) {
    if (index >= lines.size()) return nullptr;  // End of file — WHY: Bounds check
    std::string line = trim(lines[index++]);  // Trim line — WHY: Handle extra spaces
    // Find <li class="task" — WHY: Task marker
    size_t li_pos = line.find("<li class=\"task\"");
    if (li_pos == std::string::npos) return nullptr;  // Not a task — WHY: Skip non-task lines
    auto task = std::make_unique<Task>();  // RAII creation — WHY: unique_ptr for ownership
    parse_li_attributes(line, *task);  // Parse attributes — WHY: Extract status/due/tags
    // Extract title: after >, before </li> — WHY: HTML content
    size_t title_start = line.find(">") + 1;
    size_t title_end = line.find("</li>", title_start);
    if (title_end != std::string::npos) {
        std::string raw_title = trim(line.substr(title_start, title_end - title_start));  // Extract and trim — WHY: Clean input
        // Detect bullet: first non-space symbol — WHY: Handles • ○ - * etc., robust for old HTML
        size_t bullet_end = raw_title.find_first_of(" \t");
        if (bullet_end != std::string::npos) {
            task->bullet = raw_title.substr(0, bullet_end);  // Bullet — WHY: First word/symbol
            task->title = trim(raw_title.substr(bullet_end));  // Title after bullet — WHY: Trim spaces
        } else {
            task->bullet = "•";  // Default if no space — WHY: Fallback
            task->title = raw_title;  // Whole as title
        }
    }
    // Children: if next line is <ul>, recurse — WHY: Nested lists
    if (index < lines.size() && trim(lines[index]).find("<ul>") != std::string::npos) {
        index++;  // Skip <ul>
        while (index < lines.size() && trim(lines[index]).find("</ul>") == std::string::npos) {
            auto child = load_task_from_html(lines, index, depth + 1);
            if (child) task->children.push_back(std::move(child));  // Move ownership — WHY: RAII transfer
        }
        if (index < lines.size()) index++;  // Skip </ul>
    }
    return task;  // Return built task
}

// load_from_html: Public function to load from clean indented HTML file
// WHY: Parses the tidy format we write, teaches file input
bool load_from_html(const std::string& filename, Task& root) {
    std::ifstream file(filename);
    if (!file) return false;
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {  // Read all lines
        lines.push_back(line);
    }
    size_t index = 0;
    if (lines.empty() || lines[index++].find("<ul>") == std::string::npos) return false;  // Expect <ul>
    auto loaded = load_task_from_html(lines, index, 0);
    if (loaded) {
        root = std::move(*loaded);  // Move into root
    }
    return true;
}

// add_task: Adds child task
// WHY: Simple tree append, teaches vector push_back, unique_ptr creation
void add_task(Task& parent, const std::string& title, std::string bullet, const std::string& status,
              std::time_t due, const std::string& desc, const std::vector<std::string>& tags) {
    auto new_task = std::make_unique<Task>();  // RAII — WHY: unique_ptr, no manual delete
    new_task->title = title;
    new_task->bullet = bullet;
    new_task->status = status;
    new_task->created = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());  // Now — WHY: std::chrono, teaches time
    new_task->due = due;
    new_task->description = desc;
    new_task->tags = tags;
    parent.children.push_back(std::move(new_task));  // Add to parent — WHY: Move, ownership transfer
}

// print_tree: Debug print to cout
// WHY: Recursion for depth, teaches tree walking, indentation
void print_tree(const Task& root, int depth) {
    for (int i = 0; i < depth; ++i) std::cout << "  ";  // Indent
    std::cout << root.bullet << " " << root.title;
    if (root.status != "todo") std::cout << " (" << root.status << ")";  // Status only if non-default — WHY: Clean output
    std::cout << std::endl;
    for (const auto& child : root.children) {
        print_tree(*child, depth + 1);  // Recurse
    }
}



// rapid_log_parse_and_add: Parses rapid-log string and adds task
// WHY: Robust parsing, handles !due and #tags anywhere, teaches advanced string manipulation
void rapid_log_parse_and_add(const std::string& input, Task& root) {
    std::string title = trim(input);  // Trim input — WHY: Clean start
    std::string bullet = "•";  // Default bullet — WHY: UTF-8 ready
    std::time_t due = 0;  // Default no due
    std::vector<std::string> tags;  // Empty tags

    // Parse !due: anywhere — WHY: Flexible placement
    size_t due_pos = title.find("!due:");
    if (due_pos != std::string::npos) {
        size_t date_start = due_pos + 5;  // After !due:
        size_t date_end = title.find_first_of(" \t#", date_start);  // Until space, tab, or #
        if (date_end == std::string::npos) date_end = title.size();
        std::string date_str = title.substr(date_start, date_end - date_start);
        std::tm tm = {};  // Date struct
        std::istringstream ss(date_str);
        ss >> std::get_time(&tm, "%Y-%m-%d");  // Parse date
        if (!ss.fail()) due = std::mktime(&tm);  // Convert
        title.erase(due_pos, date_end - due_pos);  // Remove !due: from title — WHY: Clean title
    }

    // Parse #tags anywhere — WHY: Flexible placement
    size_t tag_pos = title.find("#");
    if (tag_pos != std::string::npos) {
        std::string tags_str = title.substr(tag_pos + 1);  // After #
        std::stringstream ss(tags_str);
        std::string tag;
        while (std::getline(ss, tag, ',')) {  // Split by comma
            tag = trim(tag);  // Trim each tag
            if (!tag.empty()) tags.push_back(tag);
        }
        title = title.substr(0, tag_pos);  // Trim tags from title
    }

    title = trim(title);  // Trim again after removals

    // Extract bullet and title — WHY: Bullet is first non-space symbol
    if (!title.empty()) {
        size_t space_pos = title.find_first_of(" \t");
        if (space_pos != std::string::npos) {
            bullet = title.substr(0, space_pos);  // Bullet
            title = trim(title.substr(space_pos));  // Title after bullet
        } else {
            bullet = title;  // Whole as bullet if no space
            title = "";
        }
    }

    // Add task — WHY: Use parsed values
    add_task(root, title, bullet, "todo", due, "", tags);
}

// delete_task: Deletes task by flat index (1-based for TUI)
// WHY: Collects all task refs in depth-first order, erases from parent's children, teaches vector ops + tree refs
void delete_task(Task& root, size_t index) {
    struct TaskRef { Task* parent; size_t child_index; };  // Helper struct — WHY: Tracks parent and position for deletion
    std::vector<TaskRef> task_refs;
    std::function<void(Task*, Task&)> collect_refs = [&](Task*, Task& task) {
        for (size_t i = 0; i < task.children.size(); ++i) {
            task_refs.push_back({&task, i});  // Collect ref — WHY: Flat list of all tasks with parents
            collect_refs(&task, *task.children[i]);  // Recurse — WHY: Depth-first order
        }
    };
    collect_refs(nullptr, root);  // Collect all — WHY: Root's children start at index 1
    if (index >= 1 && index <= task_refs.size()) {
        auto& ref = task_refs[index - 1];
        ref.parent->children.erase(ref.parent->children.begin() + ref.child_index);  // Erase — WHY: Remove from parent's vector
    }
}

// edit_task_title: Edits title of task by flat index
// WHY: Uses task refs to find and fully replace title, teaches in-place editing with clean replacement
void edit_task_title(Task& root, size_t index, const std::string& new_title) {
    struct TaskRef { Task* parent; size_t child_index; };
    std::vector<TaskRef> task_refs;
    std::function<void(Task*, Task&)> collect_refs = [&](Task*, Task& task) {
        for (size_t i = 0; i < task.children.size(); ++i) {
            task_refs.push_back({&task, i});
            collect_refs(&task, *task.children[i]);
        }
    };
    collect_refs(nullptr, root);
    if (index >= 1 && index <= task_refs.size()) {
        auto& ref = task_refs[index - 1];
        ref.parent->children[ref.child_index]->title = new_title;  // Replace fully — WHY: Clean title update, no append
    }
}

// add_subtask: Adds sub-task under parent by flat index
// WHY: Parses rapid-log input, finds parent via refs, adds as child, teaches recursive tree insertion with RAII
void add_subtask(Task& root, size_t parent_index, const std::string& input) {
    struct TaskRef { Task* parent; size_t child_index; };
    std::vector<TaskRef> task_refs;
    std::function<void(Task*, Task&)> collect_refs = [&](Task*, Task& task) {
        for (size_t i = 0; i < task.children.size(); ++i) {
            task_refs.push_back({&task, i});
            collect_refs(&task, *task.children[i]);
        }
    };
    collect_refs(nullptr, root);
    if (parent_index < 1 || parent_index > task_refs.size()) return;  // Invalid index — WHY: Bounds check
    auto& ref = task_refs[parent_index - 1];
    Task* parent = ref.parent->children[ref.child_index].get();  // Get parent task — WHY: Pointer to mutable parent

    // Parse input like rapid_log_parse_and_add
    std::string title = trim(input);
    std::string bullet = "•";
    std::time_t due = 0;
    std::vector<std::string> tags;

    // Parse !due:
    size_t due_pos = title.find("!due:");
    if (due_pos != std::string::npos) {
        size_t date_start = due_pos + 5;
        size_t date_end = title.find_first_of(" \t#", date_start);
        if (date_end == std::string::npos) date_end = title.size();
        std::string date_str = title.substr(date_start, date_end - date_start);
        std::tm tm = {};
        std::istringstream ss(date_str);
        ss >> std::get_time(&tm, "%Y-%m-%d");
        if (!ss.fail()) due = std::mktime(&tm);
        title.erase(due_pos, date_end - due_pos);
    }

    // Parse #tags
    size_t tag_pos = title.find("#");
    if (tag_pos != std::string::npos) {
        std::string tags_str = title.substr(tag_pos + 1);
        std::stringstream ss(tags_str);
        std::string tag;
        while (std::getline(ss, tag, ',')) {
            tag = trim(tag);
            if (!tag.empty()) tags.push_back(tag);
        }
        title = title.substr(0, tag_pos);
    }

    title = trim(title);

    // Extract bullet and title
    if (!title.empty()) {
        size_t space_pos = title.find_first_of(" \t");
        if (space_pos != std::string::npos) {
            bullet = title.substr(0, space_pos);
            title = trim(title.substr(space_pos));
        } else {
            bullet = title;
            title = "";
        }
    }

    // Add to parent — WHY: Use add_task on the found parent
    add_task(*parent, title, bullet, "todo", due, "", tags);
}

// print_tree_ansi: Helper for numbered tree display in TUI
// WHY: Recursively prints indented "N. bullet title" with depth, increments index flat, teaches hierarchy visualization
void print_tree_ansi(const Task& task, int& current_row, size_t& index, int depth) {
    std::string indent(depth * 2, ' ');  // 2 spaces per level — WHY: Visual hierarchy
    std::string line = indent + std::to_string(index++) + ". " + task.bullet + " " + task.title;  // Indented numbered line — WHY: Flat index with depth
    print_at(current_row++, 1, line);  // Print at left, advance row — WHY: Exact positioning
    for (const auto& child : task.children) {
        print_tree_ansi(*child, current_row, index, depth + 1);  // Recurse with depth — WHY: Depth-first display
    }
}

// print_task_summary: Clean plain-text summary for launcher
// WHY: Prints numbered indented tasks to std::cout, teaches recursive traversal for summaries
void print_task_summary(const Task& task, size_t& index, int depth) {
    std::string indent(depth * 2, ' ');  // 2 spaces per level — WHY: Simple indentation
    std::cout << indent << index++ << ". " << task.bullet << " " << task.title << std::endl;  // Plain text output — WHY: No ANSI, just cout
    for (const auto& child : task.children) {
        print_task_summary(*child, index, depth + 1);  // Recurse — WHY: Depth-first summary
    }
}