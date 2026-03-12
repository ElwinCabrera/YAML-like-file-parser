/*
 * yaml_like_file_parser.h
 * Author: Elwin Cabrera
 * Created: Mar 11, 2026
 * Last update: Mar 11, 2026
 */

#ifndef __YAML_LIKE_FILE_PARSER_H
#define __YAML_LIKE_FILE_PARSER_H

#include <stddef.h>


struct yl_parser {

  struct element **root_elements;
  int len;
};

struct element{
  int  nspace;
  int  line_num;
  //int  children_nspace;
  int  len_list;
  int  len_children;
  char *name;
  char *value;

  struct element *parent;
  struct element **children;
  char **list;
};

//public api
struct yl_parser *parse_yaml_like_file(const char *file_path);
struct element *ylp_get_element_by_nametreestr(const struct yl_parser *ylp,
                                               const char *nametreestr);
struct element *
ylp_get_element_by_nametreestr_from_elem(const struct element *root,
                                         const char *nametreestr);


void free_element(struct element *e);
void free_element_list(struct element **elist, int len);
void free_yl_parser(struct yl_parser *yl);



//TODO: make this into a library or its own file
//public helpers
void **generic_init_or_resize_list(void **l, size_t num_items, size_t item_size);
void **generic_add_to_list(void **l, void *item, int curr_len);
void generic_free_list(void **l, int list_size);

char **move_or_concat_lists(char **dest, char **other, int dest_len,
                            int other_len);


char *get_str_cpy(const char *str);
char *trim_white_space_and_quotes(char *s);
int get_leading_nspaces(const char *s);
char *trim_white_space(char *s);
char *trim_quotes(char *s);
char *trim_white_space_and_quotes(char *s);
char *get_comment_and_check_valid(char *str, const char comment_sym);

#endif // __YAML_LIKE_FILE_PARSER_H
