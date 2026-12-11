#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

/* Regular expression matching */
#include "remimu.h"

#define READBLOCK 256
#define MAX_STR 256

/* Returns entire contents of a file as a null-terminated string.
   The file must not contain any nulls itself. The array has been
   allocated using malloc/realloc and needs to be freed with free()
   by the caller. */
char *read_file(char *filename) {
    int used=0, alloced=READBLOCK;
    char *outp=malloc(READBLOCK);
    FILE *fin=fopen(filename,"r");

    assert(outp);
    assert(fin);

    while(!feof(fin)) {
        /* Attempt to read READBLOCK much into the array */
        if(alloced-used<READBLOCK) {
            alloced*=2;
            outp=realloc(outp,alloced);
        }
        int n_read=fread(outp+used,1,READBLOCK,fin);
        assert(n_read>0 && !ferror(fin));
        /* Update the array length with actual read */
        used+=n_read;
    }
    /* Clean up any excessive allocation. We know it is text,
       so to be safe we null-terminate it. */
    outp=realloc(outp,used+1);
    outp[used]='\0';
    return outp;
}

/* Representation of one tree. */
typedef struct {
    int id;
    double geo_lat;
    double geo_long;
    char species_scientific[MAX_STR];
} tree_entry;

/* Given an input CSV file read into memory, produce an array of trees */
tree_entry *process_trees(char *data,int *n_entries) {
    tree_entry *entries;
    int last_match;
    int offset=0;

    /* We are looking for these */
    char *regex=".*?([0-9]+.[0-9]+), ([0-9]+.[0-9]+);([0-9]*);[^;]*;([ A-Za-z]+);";

    /* Count how many lines of real contents there are, rough. */
    *n_entries=regex_quick_count(regex,data);
    /* Allocate room for the trees */
    entries=malloc(sizeof(tree_entry)*(*n_entries));

    for(int i=0; i<*n_entries; i++) {
        char *lat, *lon, *id, *sciname;

        /* This regex breaks the line into its parts, setting the
           pointers into the overall file. Note that it will add
           null terminations to the middle of the file array doing
           this. */
        last_match=regex_quick(
            regex,
            data,
            offset,
            4,
            &lat,
            &lon,
            &id,
            &sciname);
        assert(last_match>=0);

        offset=last_match+1;

        /* Convert the contents. */
        entries[i].geo_lat=atof(lat);
        entries[i].geo_long=atof(lon);
        entries[i].id=atoi(id);
        strncpy(entries[i].species_scientific,sciname,MAX_STR);
    }

    return entries;
}

int main(int argc, char **argv) {
    assert(argc==4);
    /* The parameters L and k as desribed in the group exercise. */
    double L=atof(argv[2]);
    int k=atoi(argv[3]);
    int how_many;

    char *data=read_file(argv[1]);


    tree_entry *trees=process_trees(data,&how_many);
    free(data);
    FILE *ut = fopen("trad.txt", "w");
    for(int i=0; i<how_many; i++) {
        fprintf(ut, "Tree %d: [%f, %f] %s\n",
            trees[i].id,
            trees[i].geo_lat,
            trees[i].geo_long,
            trees[i].species_scientific);
    }
    fclose(ut);
    free(trees);
}
