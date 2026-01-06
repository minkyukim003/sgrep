//last edit: 11/11/2024 2:25 PM

#define _GNU_SOURCE

#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

#include "mu.h"
#include "list.h"

#define USAGE \
    "Usage: sgrep [-c] [-h] [-n] [-q] [-B NUM] STR FILE, stupid."

static void
usage(int status)
{
    puts(USAGE);
    exit(status);
}

struct data{
    unsigned int count;
    char *lines[200];
    int matched[20];
};

//const: cannot edit path through the pointer
ssize_t
rc_lines(const char *path, char *string, struct data *data_instance, bool ignore)
{
    FILE *file;
    ssize_t len = 0;
    size_t n = 0;
    char *line = NULL;
    ssize_t ret = 0;
    
    char *str = string;

    file = fopen(path, "r");
    if (file  == NULL){
        ret = -errno;
        mu_die("no such file, fix your eyes.");
        goto skibidi; 
    }

    struct data *instance = data_instance;
    memset(instance -> lines, 0, sizeof(instance -> lines));

    int line_number = 0;
    int matched_index = 0; 

    while(1){
        //printf("Enter while loop.\n");
        errno = 0;
        len = getline(&line, &n, file);



        if (len == -1){
            if (errno != 0){
                ret = -errno;
            }
            goto skibidi;
        }

        //read in lines
        instance -> lines[line_number] = strdup(line);
        //printf("Index: %d Line: %s", line_number, strdup(line));
 
        line_number++;        
        ret++;

        //working
        if (ignore == true){
            if (strcasestr(line, str) != NULL){
                //printf("found string in line.\n");
                instance -> count++;
                instance -> matched[matched_index] = line_number;
                matched_index++;
            }
        }
        else{
            if (strstr(line, str) != NULL){
                //printf("found string in line.\n");
                instance -> count++;
                instance -> matched[matched_index] = line_number;
                matched_index++;
            }
        }
    }

    skibidi: 
        //printf("end of read and check.\n");
        free(line);
        if (file != NULL){
            fclose(file);
        }

    return ret;
}

int
main(int argc, char *argv[])
{
    int opt, nargs;
    bool 
        c = false, 
        n = false, 
        q = false, 
        b = false, 
        i = false, 
        v = false;

    bool suppression = false; 

    int before_context = 0;
    int start_before = 0;

    /*
     * An option that takes a required argument is followed by a ':'.
     * The leading ':' suppresses getopt_long's normal error handling.
     */

    const char *short_opts = ":hcnqB:iv";
    struct option long_opts[] = {
        //base
        {"help", no_argument, NULL, 'h'},
        {"count", no_argument, NULL, 'c'},
        {"line-number", no_argument, NULL, 'n'},
        {"quiet", no_argument, NULL, 'q'},
        {"before-context", required_argument, NULL, 'B'},

        //bonus
        {"ignore-case", no_argument, NULL, 'i'},
        {"invert-match", no_argument, NULL, 'v'},
        {NULL, 0, NULL, 0}
    };

    while (1) {
        opt = getopt_long(argc, argv, short_opts, long_opts, NULL);
        
        if (opt == -1) {
            /* processed all command-line options */
            break;
        }


        switch (opt) {
            case 'h':
                //help
                usage(0);
                break;
            case 'c':
                //count
                //printf("parsed -c.\n");
                c = true;
                suppression = true;
                break;
            case 'n':
                //line number
                //printf("parsed -n.\n");
                n = true;
                break;
            case 'q':
                //printf("parsed -q.\n");
                //quiet
                q = true;
                suppression = true;
                break;
            case 'B':
                //printf("parsed -B.\n");
                mu_str_to_int(optarg, 10, &before_context);
                //printf("Before context value: %d\n", before_context);
                //before context
                b = true; 
                break; 
            case 'i':
                //printf("parsed -i.\n");
                //ignore case
                i = true;
                break;
            case 'v':
                //printf("parsed -v.\n");
                //inverted match
                v = true;
                break;
            case '?':
                mu_die("unknown option '%c' (decimal: %d)\n", optopt, optopt);
                break;
            case ':':
                mu_die("missing option argument for option %c\n", optopt);
                break;
            default:
                mu_die("unexpected getopt_long return value: %c\n", (char)opt);
            }
    }

    /*
     * optind is the index in argv of the first non-option (that is, the first
     * positional argument).
     */

    //make flags for each option

    nargs = argc - optind;
    if (nargs != 2)
        //needs the word and the file. 
        mu_die("brother, you put in the wrong number of words bozo.");

    struct data *instance;
    instance = malloc(sizeof(struct data));

    //printf("Debug point 1.\n");

    if (rc_lines(argv[optind + 1], argv[optind], instance, i) < 0){
        mu_die("there was god damn error in reading and checking the lines.\n");
    }

    //printf("Debug point 2.\n");

    if (suppression == true){
        if (c == true){
            if(b == true){
                b = false;
            }

            printf("%d\n", (unsigned int)instance -> count);
            if(instance -> count == 0){
                exit(1);
            }
        }

        else if (q == true){
            //printf("entered q true condition.\n");
            if(instance -> count > 0){
                //printf("%d", 0);
                exit(0);
            }
            else{
                //printf("%d", 1);
                exit(1);
            }
        }

    }

    else if (suppression == false){
        //("Entered suppression false condition.\n");
        if(n == true){
            if(b == true){
                for(unsigned int i = 0; i < instance -> count; i++){
                    //printf("Entering before context option loop. \n");
                    start_before = instance -> matched[i] - before_context - 1;
                    int before_index = start_before;
                    for(int j = 0; j < before_context; j++){
                        //printf("Debug 2.5 %d.\n", start_before);
                        printf("%d:%s", before_index + 1, instance -> lines[before_index]);
                        before_index++;
                    }
                    printf("%d:%s", instance -> matched[i], instance -> lines[instance -> matched[i] - 1]);
                }
            }

            else{
                for(unsigned int i = 0; i < instance -> count; i ++){
                    printf("%d:%s", instance -> matched[i], 
                        instance -> lines[instance -> matched[i] - 1]);
                }
            }
        }

        else if(b == true){
            //printf("Entering before context bool. \n");
            for(unsigned int i = 0; i < instance -> count; i++){
                //printf("Entering before context option loop. \n");
                start_before = instance -> matched[i] - before_context - 1;
                int before_index = start_before;
                for(int j = 0; j < before_context; j++){
                    //printf("Debug 2.5 %d.\n", start_before);
                    printf("%s", instance -> lines[before_index]);
                    before_index++;
                }
                printf("%s", instance -> lines[instance -> matched[i] - 1]);
            }  
        }
        else if(v == true){

        }
        else{
            for(unsigned int i = 0; i < instance -> count; i ++){
                //printf("Debug: %d\n", instance -> matched[i]);
                printf("%s", instance -> lines[instance -> matched[i] - 1]);
            }
        }
    }

    /*
    int ind = 0;
    while(instance -> matched[ind] != 0){
        printf("%d\n", instance -> matched[ind]);
        ind++;
    }
    */

    //memory clean up

    //printf("Debug point 3.\n");
    
    for (int i = 0; i < 200; i++) {
        if (instance -> lines[i] != NULL) {
            free(instance->lines[i]);
            instance -> lines[i] = NULL; 
        }
    }

    free(instance);

    return 0;
}
