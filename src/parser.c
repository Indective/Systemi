#include "parser.h"
#include "logger.h"

#include <errno.h>
#include <string.h>

char* read_file_to_string(const char *filename)
{
    FILE *file = fopen(filename, "r");

    if (!file) 
    {
        char line[256];
        snprintf(line, sizeof(line), "Error: Could not open file %s\n", filename);
        
        log_write(ERROR, line);

        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    // +1 for null-terminator
    char *buffer = malloc(length + 1);

    if (!buffer) 
    {
        log_write(ERROR, "Error: Memory allocation failed\n");

        fclose(file);
        free(buffer);
        return NULL;
    }

    // Read the file into the buffer
    size_t read_bytes = fread(buffer, 1, length, file);

    if(feof(file))
    {
        buffer[read_bytes] = '\0';
        
        fclose(file);
        return buffer;
    }
    else if (ferror(file)) 
    {
        char line[256];
        char *error = strerror(errno);
        snprintf(line, sizeof(line), "An error occurred while reading the file : %s\n", error);

        log_write(ERROR, line);

        fclose(file);
        free(buffer);
        return NULL;
    }

    fclose(file);
    return buffer;
}

cJSON *Parse_json(const char *filename)
{
    char *string_data = read_file_to_string(filename);

    if (!string_data) 
    {
        log_write(ERROR, "JSON file empty\n");

        free(string_data);
        return NULL;
    }

    cJSON *json_data = cJSON_Parse(string_data);

    if (!json_data) 
    {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) 
        {
            char line[256];
            snprintf(line, sizeof(line), "Error before: %s\n", error_ptr);

            log_write(ERROR, line);
        }

        free(string_data);
        return NULL;
    }

    return json_data;
}

