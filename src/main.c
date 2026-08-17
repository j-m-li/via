/* Main entry point */
#include "editor.h"
#include <stdio.h>

int main(int argc, char *argv[])
{
    Editor *ed;
    const char *filename;
    
    ed = editor_new();
    if (!ed) {
        fprintf(stderr, "Failed to create editor\n");
        return 1;
    }
    
    if (argc > 1) {
        filename = argv[1];
        if (editor_open_file(ed, filename) != 0) {
            fprintf(stderr, "Failed to open file: %s\n", filename);
        }
    }
    
    editor_run(ed);
    editor_free(ed);
    
    return 0;
}
