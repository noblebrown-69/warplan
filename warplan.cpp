#include <gtk/gtk.h>  // GTK for native GUI — WHY: Lightweight, portable, teaches widget-based UI without web deps, zero bloat, single-window GUI
#include <string>    // For std::string — text handling, teaches modern C++ strings
#include <filesystem> // For std::filesystem — creates ./Docs/, teaches C++17 filesystem, portability
#include <chrono>    // For dates — today's file, teaches std::chrono for time handling
#include <iomanip>   // For date formatting — YYYY-MM-DD, teaches stream manipulators
#include <sstream>   // For string building — date string, teaches stringstreams
#include <fstream>   // For file I/O — saves/loads flat HTML, teaches file persistence

// WHY warplan.cpp: Entire app in one file — teaches GTK3 basics, GtkTextView for fast native editing, bullet-journal logic, dated HTML auto-save
// ARCHITECTURE: GTK window with GtkTextView for plain-text bullet journaling, auto-saves to ./Docs/WarPlan_YYYY-MM-DD.html, feels like sticky-note app
// PORTABILITY: One binary + ./Docs/, Dropbox-ready, zero external deps, pure native GUI, teaches tools of dominance

// Global status label for save feedback — WHY: Visible feedback teaches UX, global for simplicity in single-file app
GtkWidget *status_label;
// Global buffer for menu callbacks — WHY: Access buffer in callbacks, teaches global state
GtkTextBuffer *global_buffer;

// Get today's date for filename — WHY: Dated files like Shoin/Monastery, teaches std::chrono, portability
std::string get_today_date() {
    auto now = std::chrono::system_clock::now();  // Get current time — teaches system_clock
    auto time = std::chrono::system_clock::to_time_t(now);  // Convert to time_t — teaches time conversion
    std::tm tm = *std::localtime(&time);  // Local time — teaches tm struct
    std::stringstream ss;  // String stream for formatting — teaches stringstreams
    ss << std::put_time(&tm, "%Y-%m-%d");  // Format as YYYY-MM-DD — teaches put_time
    return ss.str();
}

// Load text from today's flat HTML file — WHY: Reads dated file, extracts <pre> content, teaches file I/O, HTML parsing basics
std::string load_text() {
    std::filesystem::create_directory("./Docs");  // Ensure ./Docs/ exists — teaches filesystem, self-contained storage
    std::string filename = "./Docs/WarPlan_" + get_today_date() + ".html";  // Build filename — teaches string concat
    std::ifstream file(filename);  // Open file — teaches ifstream
    if (!file) return "• ";  // Start with first bullet if no file — teaches default state
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());  // Read entire file — teaches iterators
    size_t pre_start = content.find("<pre>");  // Find <pre> — teaches string find
    size_t pre_end = content.find("</pre>", pre_start);  // Find </pre> — teaches find with offset
    if (pre_start == std::string::npos || pre_end == std::string::npos) return "• ";  // Fallback — teaches error handling
    std::string text = content.substr(pre_start + 5, pre_end - pre_start - 5);  // Extract text — teaches substr
    return text;
}

// Save text to dated flat HTML file — WHY: Wraps text in <pre>, saves to today's file, teaches file output, flat HTML
void save_text(const std::string& text) {
    std::string filename = "./Docs/WarPlan_" + get_today_date() + ".html";  // Build filename — teaches string concat
    std::ofstream file(filename);  // Open file for writing — teaches ofstream
    file << "<html><body><pre>\n" << text << "\n</pre></body></html>\n";  // Write HTML — teaches output streams, flat HTML
}

// Save callback — WHY: Gets text from GtkTextBuffer, saves, updates status, teaches buffer access and feedback
void save(GtkTextBuffer *buffer) {
    GtkTextIter start, end;  // Iterators for text bounds — teaches GtkTextIter
    gtk_text_buffer_get_bounds(buffer, &start, &end);  // Get all text — teaches buffer bounds
    gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);  // Extract text — teaches get_text
    save_text(text);  // Save it — teaches function calls
    g_free(text);  // Free memory — teaches GTK memory management
    // Update status label — WHY: Visible feedback, teaches label updates
    std::string msg = "Saved to WarPlan_" + get_today_date() + ".html";
    gtk_label_set_text(GTK_LABEL(status_label), msg.c_str());
}

// Menu callbacks — WHY: Handle menu actions, teaches GTK menu system
void on_save_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem; (void)user_data;  // Suppress warnings
    save(global_buffer);  // Save — teaches callback usage
}

void on_save_as_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem; (void)user_data;  // Suppress warnings
    GtkWidget *dialog = gtk_file_chooser_dialog_new("Save As", NULL, GTK_FILE_CHOOSER_ACTION_SAVE,
                                                    "_Cancel", GTK_RESPONSE_CANCEL,
                                                    "_Save", GTK_RESPONSE_ACCEPT, NULL);  // File chooser dialog — teaches dialogs
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), "./Docs");  // Default to Docs — teaches chooser defaults
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));  // Get filename — teaches chooser
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(global_buffer, &start, &end);
        gchar *text = gtk_text_buffer_get_text(global_buffer, &start, &end, FALSE);
        std::ofstream file(filename);  // Save to file — teaches file output
        file << text;
        g_free(text);
        g_free(filename);
        gtk_label_set_text(GTK_LABEL(status_label), "Saved As...");  // Update status
    }
    gtk_widget_destroy(dialog);  // Destroy dialog — teaches cleanup
}

void on_open_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem; (void)user_data;  // Suppress warnings
    GtkWidget *dialog = gtk_file_chooser_dialog_new("Open", NULL, GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    "_Cancel", GTK_RESPONSE_CANCEL,
                                                    "_Open", GTK_RESPONSE_ACCEPT, NULL);  // File chooser dialog — teaches dialogs
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), "./Docs");  // Default to Docs — teaches chooser defaults
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));  // Get filename — teaches chooser
        std::ifstream file(filename);  // Open file — teaches file input
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        gtk_text_buffer_set_text(global_buffer, content.c_str(), -1);  // Set buffer — teaches buffer setting
        g_free(filename);
        gtk_label_set_text(GTK_LABEL(status_label), "Opened file");  // Update status
    }
    gtk_widget_destroy(dialog);  // Destroy dialog — teaches cleanup
}

void on_quit_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem; (void)user_data;  // Suppress warnings
    gtk_main_quit();  // Quit — teaches quit
}

// Edit menu callbacks — WHY: Menu alternatives to keys, teaches menu callbacks
void on_indent_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem; (void)user_data;  // Suppress warnings
    // Indent current line: insert 2 spaces at line start — WHY: Same as Tab, teaches shared logic
    GtkTextIter iter;  // Cursor — teaches iter
    gtk_text_buffer_get_iter_at_mark(global_buffer, &iter, gtk_text_buffer_get_insert(global_buffer));  // Get position — teaches marks
    GtkTextIter line_start;  // Line start — teaches iter
    gtk_text_buffer_get_iter_at_line(global_buffer, &line_start, gtk_text_iter_get_line(&iter));  // Get line start — teaches line iters
    gtk_text_buffer_insert(global_buffer, &line_start, "  ", -1);  // Insert at line start — teaches insert at position
}

void on_outdent_activate(GtkMenuItem *menuitem, gpointer user_data) {
    (void)menuitem; (void)user_data;  // Suppress warnings
    // Outdent current line: remove 2 spaces from line start — WHY: Same as Shift-Tab, teaches shared logic
    GtkTextIter iter;  // Cursor — teaches iter
    gtk_text_buffer_get_iter_at_mark(global_buffer, &iter, gtk_text_buffer_get_insert(global_buffer));  // Get position — teaches marks
    GtkTextIter line_start;  // Line start — teaches iter
    gtk_text_buffer_get_iter_at_line(global_buffer, &line_start, gtk_text_iter_get_line(&iter));  // Get line start — teaches line iters
    GtkTextIter end = line_start;  // End iter — teaches iter
    gtk_text_iter_forward_chars(&end, 2);  // Move forward 2 — teaches char movement
    gchar *start_text = gtk_text_buffer_get_text(global_buffer, &line_start, &end, FALSE);  // Get 2 chars — teaches text extraction
    if (std::string(start_text) == "  ") {  // Check for spaces — teaches string compare
        gtk_text_buffer_delete(global_buffer, &line_start, &end);  // Delete spaces — teaches buffer delete
    }
    g_free(start_text);  // Free — teaches cleanup
}

// Destroy callback — WHY: Saves on close, quits app, teaches signal handling, reliable auto-save
void on_destroy(GtkWidget *widget, GtkTextBuffer *buffer) {
    (void)widget;  // Suppress unused parameter warning — teaches warning suppression
    save(buffer);  // Save on destroy — teaches reliable auto-save
    gtk_main_quit();  // Quit after save — teaches clean exit
}

// Key press handler — WHY: Handles Enter/Tab/Shift-Tab for bullet logic, teaches event handling, key codes
gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, GtkTextBuffer *buffer) {
    (void)widget;  // Suppress unused parameter warning — teaches warning suppression
    if (event->keyval == GDK_KEY_Return) {  // Enter key — teaches keyval checking
        // Insert new line with • matching current indent — WHY: Bullet journal behavior, teaches text manipulation
        GtkTextIter iter;  // Cursor position — teaches iter
        gtk_text_buffer_get_iter_at_mark(buffer, &iter, gtk_text_buffer_get_insert(buffer));  // Get insert mark — teaches marks
        GtkTextIter line_start = iter;  // Copy iter — teaches iter copying
        gtk_text_iter_set_line_offset(&line_start, 0);  // Go to line start — teaches line offsets
        gchar *line_text = gtk_text_buffer_get_text(buffer, &line_start, &iter, FALSE);  // Get line text — teaches partial text
        std::string line(line_text);  // Convert to string — teaches gchar to string
        g_free(line_text);  // Free memory — teaches cleanup
        size_t indent_end = line.find_first_not_of(" ");  // Find indent end — teaches string find
        std::string indent = (indent_end != std::string::npos) ? line.substr(0, indent_end) : "";  // Extract indent — teaches substr
        std::string insert = "\n" + indent + "• ";  // Build insert string — teaches string concat
        gtk_text_buffer_insert(buffer, &iter, insert.c_str(), -1);  // Insert text — teaches buffer insert
        return TRUE;  // Prevent default — teaches event consumption
    } else if (event->keyval == GDK_KEY_Tab) {  // Tab key — teaches keyval
        if (event->state & GDK_SHIFT_MASK) {  // Shift-Tab — teaches modifier checking
            // Outdent current line: remove 2 spaces from line start — WHY: Bullet journal outdent, teaches line manipulation
            GtkTextIter iter;  // Cursor — teaches iter
            gtk_text_buffer_get_iter_at_mark(buffer, &iter, gtk_text_buffer_get_insert(buffer));  // Get position — teaches marks
            GtkTextIter line_start;  // Line start — teaches iter
            gtk_text_buffer_get_iter_at_line(buffer, &line_start, gtk_text_iter_get_line(&iter));  // Get line start — teaches line iters
            GtkTextIter end = line_start;  // End iter — teaches iter
            gtk_text_iter_forward_chars(&end, 2);  // Move forward 2 — teaches char movement
            gchar *start_text = gtk_text_buffer_get_text(buffer, &line_start, &end, FALSE);  // Get 2 chars — teaches text extraction
            if (std::string(start_text) == "  ") {  // Check for spaces — teaches string compare
                gtk_text_buffer_delete(buffer, &line_start, &end);  // Delete spaces — teaches buffer delete
            }
            g_free(start_text);  // Free — teaches cleanup
        } else {
            // Indent current line: insert 2 spaces at line start — WHY: Bullet journal indent, teaches line manipulation
            GtkTextIter iter;  // Cursor — teaches iter
            gtk_text_buffer_get_iter_at_mark(buffer, &iter, gtk_text_buffer_get_insert(buffer));  // Get position — teaches marks
            GtkTextIter line_start;  // Line start — teaches iter
            gtk_text_buffer_get_iter_at_line(buffer, &line_start, gtk_text_iter_get_line(&iter));  // Get line start — teaches line iters
            gtk_text_buffer_insert(buffer, &line_start, "  ", -1);  // Insert at line start — teaches insert at position
        }
        return TRUE;  // Prevent default — teaches consumption
    } else if (event->keyval == GDK_KEY_s && (event->state & GDK_CONTROL_MASK)) {  // Ctrl+S — teaches key combos
        save(buffer);  // Save — teaches callbacks
        return TRUE;  // Prevent default — teaches consumption
    }
    return FALSE;  // Allow default — teaches event propagation
}

int main(int argc, char* argv[]) {
    gtk_init(&argc, &argv);  // Init GTK — WHY: Starts GUI event loop, teaches GTK initialization

    std::string initial_text = load_text();  // Load text — teaches startup logic

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);  // Create window — WHY: Native resizable window, feels like sticky-note, teaches GTK widgets
    gtk_window_set_title(GTK_WINDOW(window), "WarPlan");  // Set title — teaches window properties
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);  // Default size — teaches sizing
    gtk_window_set_resizable(GTK_WINDOW(window), TRUE);  // Resizable — teaches resizability

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);  // Vertical box — WHY: Layout container, teaches GTK boxes
    gtk_container_add(GTK_CONTAINER(window), vbox);  // Add box to window — teaches container adding

    // Menu bar — WHY: Standard menu, teaches GTK menu system
    GtkWidget *menubar = gtk_menu_bar_new();  // Menu bar — teaches menu bar
    gtk_box_pack_start(GTK_BOX(vbox), menubar, FALSE, FALSE, 0);  // Pack menubar — teaches packing

    GtkWidget *file_menu = gtk_menu_new();  // File menu — teaches menus
    GtkWidget *file_item = gtk_menu_item_new_with_label("File");  // File item — teaches menu items
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(file_item), file_menu);  // Set submenu — teaches submenus
    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), file_item);  // Append to bar — teaches menu shell

    GtkWidget *save_item = gtk_menu_item_new_with_label("Save");  // Save item — teaches items
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), save_item);  // Append — teaches appending
    g_signal_connect(save_item, "activate", G_CALLBACK(on_save_activate), NULL);  // Connect — teaches signals

    GtkWidget *save_as_item = gtk_menu_item_new_with_label("Save As...");  // Save As item
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), save_as_item);
    g_signal_connect(save_as_item, "activate", G_CALLBACK(on_save_as_activate), NULL);

    GtkWidget *open_item = gtk_menu_item_new_with_label("Open...");  // Open item
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), open_item);
    g_signal_connect(open_item, "activate", G_CALLBACK(on_open_activate), NULL);

    GtkWidget *quit_item = gtk_menu_item_new_with_label("Quit");  // Quit item
    gtk_menu_shell_append(GTK_MENU_SHELL(file_menu), quit_item);
    g_signal_connect(quit_item, "activate", G_CALLBACK(on_quit_activate), NULL);

    // Edit menu — WHY: Keyboard alternatives, teaches menu expansion
    GtkWidget *edit_menu = gtk_menu_new();  // Edit menu — teaches menus
    GtkWidget *edit_item = gtk_menu_item_new_with_label("Edit");  // Edit item — teaches menu items
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(edit_item), edit_menu);  // Set submenu — teaches submenus
    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), edit_item);  // Append to bar — teaches menu shell

    GtkWidget *indent_item = gtk_menu_item_new_with_label("Indent");  // Indent item — teaches items
    gtk_menu_shell_append(GTK_MENU_SHELL(edit_menu), indent_item);  // Append — teaches appending
    g_signal_connect(indent_item, "activate", G_CALLBACK(on_indent_activate), NULL);  // Connect — teaches signals

    GtkWidget *outdent_item = gtk_menu_item_new_with_label("Outdent");  // Outdent item
    gtk_menu_shell_append(GTK_MENU_SHELL(edit_menu), outdent_item);
    g_signal_connect(outdent_item, "activate", G_CALLBACK(on_outdent_activate), NULL);

    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);  // Scrolled window — WHY: Allows scrolling, teaches containers
    gtk_box_pack_start(GTK_BOX(vbox), scrolled_window, TRUE, TRUE, 0);  // Pack scrolled — teaches box packing

    GtkWidget *text_view = gtk_text_view_new();  // Text view — WHY: Plain text editor, fast native, teaches GtkTextView
    gtk_container_add(GTK_CONTAINER(scrolled_window), text_view);  // Add to scrolled — teaches nesting
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));  // Get buffer — teaches buffer access
    global_buffer = buffer;  // Set global — teaches global assignment

    gtk_text_buffer_set_text(buffer, initial_text.c_str(), -1);  // Set initial text — teaches buffer setting

    status_label = gtk_label_new("Ready");  // Status label — WHY: Feedback display, teaches labels
    gtk_box_pack_start(GTK_BOX(vbox), status_label, FALSE, FALSE, 0);  // Pack label — teaches packing

    g_signal_connect(window, "destroy", G_CALLBACK(on_destroy), buffer);  // Connect destroy — teaches reliable auto-save
    g_signal_connect(text_view, "key-press-event", G_CALLBACK(on_key_press), buffer);  // Connect key press — teaches event signals

    gtk_widget_show_all(window);  // Show window — teaches widget showing
    gtk_main();  // Run event loop — teaches main loop

    return 0;
}
