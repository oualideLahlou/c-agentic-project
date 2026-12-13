#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TASKS 1000
#define TITLE_SIZE 200
#define INPUT_SIZE 512
#define SAVE_FILE "tasks.txt"

typedef struct {
    int id;
    char title[TITLE_SIZE];
    int completed;
} Task;

static int read_line(char *buffer, size_t size)
{
    size_t length;

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        if (length > 1 && buffer[length - 2] == '\r') {
            buffer[length - 2] = '\0';
        }
        return 1;
    }

    if (!feof(stdin)) {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) {
        }
        return -1;
    }

    return 1;
}

static int parse_int(const char *text, int *value)
{
    char *end;
    long parsed;

    while (isspace((unsigned char)*text)) {
        text++;
    }
    if (*text == '\0') {
        return 0;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX || end == text) {
        return 0;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return 0;
    }

    *value = (int)parsed;
    return 1;
}

static int title_is_blank(const char *title)
{
    while (*title != '\0') {
        if (!isspace((unsigned char)*title)) {
            return 0;
        }
        title++;
    }
    return 1;
}

static void load_tasks(Task tasks[], int *count, int *next_id)
{
    FILE *file = fopen(SAVE_FILE, "r");
    char line[INPUT_SIZE];
    int highest_id = 0;

    *count = 0;
    *next_id = 1;
    if (file == NULL) {
        return;
    }

    while (fgets(line, sizeof(line), file) != NULL && *count < MAX_TASKS) {
        char *first_separator = strchr(line, '|');
        char *second_separator;
        char *title;
        size_t title_length;
        int id;
        int completed;
        int duplicate = 0;
        int index;

        if (first_separator == NULL) {
            continue;
        }
        *first_separator = '\0';
        second_separator = strchr(first_separator + 1, '|');
        if (second_separator == NULL) {
            continue;
        }
        *second_separator = '\0';

        if (!parse_int(line, &id) || id <= 0 ||
            !parse_int(first_separator + 1, &completed) ||
            (completed != 0 && completed != 1)) {
            continue;
        }

        title = second_separator + 1;
        title[strcspn(title, "\r\n")] = '\0';
        title_length = strlen(title);
        if (title_length == 0 || title_length >= TITLE_SIZE || title_is_blank(title)) {
            continue;
        }

        for (index = 0; index < *count; index++) {
            if (tasks[index].id == id) {
                duplicate = 1;
                break;
            }
        }
        if (duplicate) {
            continue;
        }

        tasks[*count].id = id;
        tasks[*count].completed = completed;
        memcpy(tasks[*count].title, title, title_length + 1);
        (*count)++;
        if (id > highest_id) {
            highest_id = id;
        }
    }

    fclose(file);
    *next_id = highest_id == INT_MAX ? 0 : highest_id + 1;
}

static int save_tasks(const Task tasks[], int count)
{
    FILE *file = fopen(SAVE_FILE, "w");
    int index;
    int success = 1;

    if (file == NULL) {
        perror("Could not open tasks.txt for writing");
        return 0;
    }

    for (index = 0; index < count; index++) {
        if (fprintf(file, "%d|%d|%s\n", tasks[index].id,
                    tasks[index].completed, tasks[index].title) < 0) {
            success = 0;
            break;
        }
    }

    if (fclose(file) != 0) {
        success = 0;
    }
    if (!success) {
        perror("Could not save tasks");
    }
    return success;
}

static void add_task(Task tasks[], int *count, int *next_id)
{
    char title[INPUT_SIZE];
    int result;

    if (*count >= MAX_TASKS) {
        printf("Task list is full (maximum %d tasks).\n", MAX_TASKS);
        return;
    }
    if (*next_id <= 0) {
        printf("No more task IDs are available.\n");
        return;
    }

    printf("Enter task title: ");
    result = read_line(title, sizeof(title));
    if (result == 0) {
        printf("Input ended; task was not added.\n");
        return;
    }
    if (result < 0 || strlen(title) >= TITLE_SIZE) {
        printf("Title is too long (maximum %d characters).\n", TITLE_SIZE - 1);
        return;
    }
    if (title_is_blank(title)) {
        printf("Task title cannot be empty.\n");
        return;
    }

    tasks[*count].id = *next_id;
    strcpy(tasks[*count].title, title);
    tasks[*count].completed = 0;
    (*count)++;
    if (*next_id == INT_MAX) {
        *next_id = 0;
    } else {
        (*next_id)++;
    }
    printf("Added task %d.\n", tasks[*count - 1].id);
}

static void list_tasks(const Task tasks[], int count)
{
    int index;

    if (count == 0) {
        printf("No tasks yet.\n");
        return;
    }

    for (index = 0; index < count; index++) {
        printf("%d. [%c] %s\n", tasks[index].id,
               tasks[index].completed ? 'x' : ' ', tasks[index].title);
    }
}

static void complete_task(Task tasks[], int count)
{
    char input[INPUT_SIZE];
    int id;
    int index;
    int result;

    printf("Enter task ID to complete: ");
    result = read_line(input, sizeof(input));
    if (result == 0) {
        printf("Input ended; no task was changed.\n");
        return;
    }
    if (result < 0 || !parse_int(input, &id) || id <= 0) {
        printf("Invalid task ID.\n");
        return;
    }

    for (index = 0; index < count; index++) {
        if (tasks[index].id == id) {
            if (tasks[index].completed) {
                printf("Task %d is already completed.\n", id);
            } else {
                tasks[index].completed = 1;
                printf("Task %d marked completed.\n", id);
            }
            return;
        }
    }
    printf("No task found with ID %d.\n", id);
}

int main(void)
{
    Task tasks[MAX_TASKS];
    int count;
    int next_id;
    char input[INPUT_SIZE];
    int running = 1;

    load_tasks(tasks, &count, &next_id);
    printf("Loaded %d task(s).\n", count);

    while (running) {
        int choice;
        int result;

        printf("\nTo-Do List Manager\n");
        printf("1. Add a task\n");
        printf("2. List tasks\n");
        printf("3. Complete a task\n");
        printf("4. Save tasks\n");
        printf("5. Exit\n");
        printf("Choose an option: ");

        result = read_line(input, sizeof(input));
        if (result == 0) {
            printf("\nInput ended; saving and exiting.\n");
            break;
        }
        if (result < 0 || !parse_int(input, &choice)) {
            printf("Invalid choice. Enter a number from 1 to 5.\n");
            continue;
        }

        switch (choice) {
        case 1:
            add_task(tasks, &count, &next_id);
            break;
        case 2:
            list_tasks(tasks, count);
            break;
        case 3:
            complete_task(tasks, count);
            break;
        case 4:
            if (save_tasks(tasks, count)) {
                printf("Saved %d task(s) to %s.\n", count, SAVE_FILE);
            }
            break;
        case 5:
            running = 0;
            break;
        default:
            printf("Invalid choice. Enter a number from 1 to 5.\n");
            break;
        }
    }

    if (save_tasks(tasks, count)) {
        printf("Tasks saved to %s. Goodbye.\n", SAVE_FILE);
    }
    return 0;
}