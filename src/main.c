#include <dirent.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum FileCategory { IMAGE = 0, DOCUMENT, MISC } FileCategory;

typedef struct ExtensionCategoryMapping {
    const char* extension_name;
    FileCategory file_category;
} ExtensionCategoryMapping;

static const ExtensionCategoryMapping EXTENSION_MAP[] = {
    {".jpg", IMAGE},     {".jpeg", IMAGE},    {".png", IMAGE},
    {".gif", IMAGE},     {".bmp", IMAGE},     {".svg", IMAGE},
    {".txt", DOCUMENT},  {".pdf", DOCUMENT},  {".doc", DOCUMENT},
    {".docx", DOCUMENT}, {".xls", DOCUMENT},  {".xlsx", DOCUMENT},
    {".ppt", DOCUMENT},  {".pptx", DOCUMENT},
};

typedef struct CategoryDirNames {
    FileCategory category;
    const char* dirName;
} CategoryDirNames;

static const CategoryDirNames CATEGORY_NAMES[] = {
    {IMAGE, "Images"},
    {DOCUMENT, "Documents"},
    {MISC, "Miscellaneous"},
};
const int CATEGORY_NAME_COUNT = sizeof(CATEGORY_NAMES)/sizeof(CategoryDirNames);

const char* filecategory_to_dirname(FileCategory file_category) {
    switch (file_category) {
        case IMAGE:
            return "Images";
        case DOCUMENT:
            return "Documents";
        case MISC:
            return "Miscellaneous";
    }
    return "";
}

static const int EXTENSION_MAP_COUNT =
    sizeof(EXTENSION_MAP) / sizeof(EXTENSION_MAP[0]);

typedef struct FileList {
    char** names;
    int count;
    int capacity;
} FileList;

static const size_t FILELIST_STARTING_CHUNK = 8;
static const FileList EMPTY_FILELIST = {NULL, 0, 0};
FileList list_directory(const char* path) {
    FileList result = EMPTY_FILELIST;

    DIR* target_dir = opendir(".");
    struct dirent* entry;
    if (!target_dir) {
        fprintf(stderr, "ERR: Failed to open directory");
        return EMPTY_FILELIST;
    }
    while ((entry = readdir(target_dir)) != NULL) {
        if (result.count == result.capacity) {
            if (result.capacity == 0) {
                result.capacity = FILELIST_STARTING_CHUNK;
            } else {
                result.capacity *= 2;
            }
            result.names =
                (char**)realloc(result.names, sizeof(char*) * result.capacity);
        }
        result.names[result.count] = strdup(entry->d_name);
        if (!result.names[result.count]) {
            fprintf(stderr, "ERR : Failed to do strdup in list_directory");
            return EMPTY_FILELIST;
        }
        result.count++;
    }
    closedir(target_dir);

    return result;
}

void free_filelist(FileList* target) {
    for (int i = 0; i < target->count; i++) {
        free(target->names[i]);
    }
    free(target->names);
    *target = EMPTY_FILELIST;
}

bool has_suffix(const char* target, const char* suffix) {
    int target_length = strlen(target);
    int suff_length = strlen(suffix);
    if (target_length < suff_length) {
        return false;
    }
    return (strcmp(target + target_length - suff_length, suffix) == 0);
}

FileCategory catagorize_filename(const char* filename) {
    for (int i = 0; i < EXTENSION_MAP_COUNT; i++) {
        if (has_suffix(filename, EXTENSION_MAP[i].extension_name)) {
            return EXTENSION_MAP[i].file_category;
        }
    }
    return MISC;
}

const char* filecategory_to_string(FileCategory file_category) {
    switch (file_category) {
        case IMAGE:
            return "IMAGE";
        case DOCUMENT:
            return "DOCUMENT";
        case MISC:
            return "MISC";
    }
    return "Unknown File Category";
}

void make_directories() {
    struct stat st = {0};
    for(int i = 0;i < CATEGORY_NAME_COUNT;i++) {
        if(stat(CATEGORY_NAMES[i].dirName, &st) == -1) {
            mkdir(CATEGORY_NAMES[i].dirName, 0755);
        }
    }
}

bool is_directory(const char* path) {
    struct stat path_stat;
    if(stat(path, &path_stat) != 0) {
        return 0;
    }
    return S_ISDIR(path_stat.st_mode);
}

int main(int argc, const char* argv[]) {
    char path_buffer[256];
    if(argc <= 1) {
        strcpy(path_buffer, ".");
    }
    else {
        strcpy(path_buffer, argv[1]);
    }

    FileList filelist = list_directory(".");
    make_directories();
    for (int i = 2; i < filelist.count; i++) {
        if(is_directory(filelist.names[i])) continue;
        FileCategory file_category = catagorize_filename(filelist.names[i]);
        char buffer[2048];
        sprintf(buffer, "%s/%s", filecategory_to_dirname(file_category),filelist.names[i]);
        buffer[2047]  = '\0';
        if(rename(filelist.names[i], buffer) != 0) {
            fprintf(stderr, "Error: Failed to move file");
            return 1;
        }
    }

    free_filelist(&filelist);

    return 0;
}
