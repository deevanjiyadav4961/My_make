#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX_LINE 1024

/* Remove trailing spaces, tabs, '\r', and '\n' from the end of a string. */
static void trim_right(char *s) {
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[len - 1] = '\0';
        len--;
    }
}

/* Return a pointer to the first non-whitespace character in a string. */
static char *skip_left(char *s) {
    while (*s != '\0' && isspace((unsigned char)*s)) {
        s++;
    }
    return s;
}

int main(int argc, char *argv[]) {
    /* 1. Accept build file name from command line: ./mymake MyMakefile */
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <build_file>\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];

    /* 2. Open the build file for reading only. */
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: could not open '%s'\n", filename);
        return 1;
    }

    /* 3. Read the file line by line and classify each line. */
    char line[MAX_LINE];
    int line_no = 0;
    int seen_target = 0; /* Tracks whether a target line appeared before commands. */

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;

        /* Guard against lines longer than MAX_LINE - 1 bytes. */
        size_t raw_len = strlen(line);
        if (raw_len == sizeof(line) - 1 && line[raw_len - 1] != '\n' && !feof(fp)) {
            fprintf(stderr, "Syntax error on line %d: line too long (max %d chars)\n",
                    line_no, MAX_LINE - 1);
            fclose(fp);
            return 1;
        }

        trim_right(line);

        char *trimmed = skip_left(line);

        /* Ignore blank lines and '#' comment lines. */
        if (*trimmed == '\0' || *trimmed == '#') {
            continue;
        }

        /* Case A: Indented line -> build command belonging to the last target. */
        if (line[0] == '\t' || line[0] == ' ') {
            if (!seen_target) {
                fprintf(stderr, "Syntax error on line %d: command before any target: '%s'\n",
                        line_no, trimmed);
                fclose(fp);
                return 1;
            }
            printf("Command: %s\n", trimmed);
            continue;
        }

        /* Case B: Non-indented line -> must have format "target: dep1 dep2 ..." */
        char *colon = strchr(line, ':');
        if (colon == NULL) {
            fprintf(stderr, "Syntax error on line %d: missing ':' in '%s'\n",
                    line_no, line);
            fclose(fp);
            return 1;
        }

        /* Replace ':' with '\0' to split line into two C strings in place. */
        *colon = '\0';

        char *target = skip_left(line);
        trim_right(target);
        if (*target == '\0') {
            fprintf(stderr, "Syntax error on line %d: empty target name\n", line_no);
            fclose(fp);
            return 1;
        }

        seen_target = 1;

        printf("\nTarget: %s\n", target);
        printf("Dependencies:");

        /* Walk whitespace-separated dependency names after ':'. */
        char *deps = colon + 1;
        char *tok = strtok(deps, " \t");
        if (tok == NULL) {
            printf(" (none)");
        } else {
            while (tok != NULL) {
                printf(" %s", tok);
                tok = strtok(NULL, " \t");
            }
        }
        printf("\n");
    }

    /* 4. Always close the file handle before exiting. */
    fclose(fp);
    return 0;
}
