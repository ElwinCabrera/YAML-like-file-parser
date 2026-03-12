#include <stdio.h>
#include <stdlib.h>

#include "../src/yaml_like_file_parser.h"

int main(int argc, char *argv[]){


  if (argc != 2) {
    fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
    exit(EXIT_FAILURE);
  }


  const char *in_path = argv[1];

  struct yl_parser *ylp = parse_yaml_like_file(in_path);
  if(!ylp){
    fprintf(stderr, "Could not parse YAML like file. Exiting\n");
    return EXIT_FAILURE;
  }

  free_yl_parser(ylp);

  return EXIT_SUCCESS;
}

// void recreate_and_test(char *in_path){
//
// }
