/*
 * yaml_like_file_parser.c
 * Author: Elwin Cabrera
 * Created: Feb 10, 2026
 * Last update: Mar 11, 2026
 */

//TODO: add 'use_version: $v1' functionality
//TODO: enforce .ylf file extension?
//TODO: code clean up
//TODO: add better error handling
//TODO: spelling & grammar
//TODO: make a library full of useful utility functions
//TODO && FIXME: In the 'get_elements()' function im doing too much recursion
//               the max recursion depth is the same as the number of lines in
//               the file. There is a way to make this iterative but, bc im lazy
//               im keeping this implementation for now.

//#include <errno.h>

#include <stdlib.h>

#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "yaml_like_file_parser.h"
//#include "yamal_like_file_parser_private.h"

#define MAX_LINE_LEN 4096


struct parser_info {
  long cur_fpos;
  int cur_line_num;
  int cur_nspace;
  char *line_buf;


  char **list_cache;
  int nspace_line_cache;
  int len_cache;
  //char flush_cache;

  struct root_elems *re;

  //char **errors;
  int err;

};

struct root_elems{
  int len;
  int nspace;
  struct element **elems;
};



/************************* HELPERS ********************************************/
void **
generic_init_or_resize_list(void **l, size_t num_items, size_t item_size){
  void **new_l;
  if(l == NULL) {
    new_l = calloc(num_items, item_size);
  } else {

    new_l = realloc(l, num_items * item_size  );
    new_l[num_items-1] = 0;
  }
  if (new_l == NULL){
    //an error occured allocating memory
    //free(e)
    exit(0);
  }
  return new_l;
}

void **generic_add_to_list(void **l, void *item, int curr_len){
  //TODO: create a container to manage a dynamic list

  l = generic_init_or_resize_list(l, curr_len + 1, sizeof(void*));

  void **p = l;
  p += curr_len;
  *p = item;

  return l;
}

void generic_free_list(void **l, int list_size){
  if(!l)
    return;
  int i = 0;
  while (i < list_size) {
    if (l[i]){
      free(l[i]);
      l[i] = NULL;
    }
    ++i;
  }
  if(l)
    free(l);
}

char **
move_or_concat_lists(char **dest, char **other, int dest_len, int other_len){
  if(other == NULL || other_len <= 0){
    return dest;
  }
  if(dest == NULL && dest_len == 0) {
    return other;
  }

  char **updated_list = dest;
  int cur_len = dest_len;
  //int new_len = dest_len + other_len;

  int i = 0;
  while(i < other_len){
    updated_list = (char**) generic_add_to_list((void**)updated_list,
                                                other[i], cur_len);

    //updated_list[cur_len] = other[i];
    other[i] = NULL;
    ++cur_len;
    ++i;
  }

  // dest = updated_list;

  return updated_list;

}

int get_leading_nspaces(const char *s){
  if(!s || *s == '\0')
    return 0;

  int res =0;
  while(s && s[res] == ' ')
    ++res;
  return res;
}

char *trim_white_space(char *s){
  if (s == NULL || *s == '\0') {
    return NULL;
  }
  int s_len = strlen(s);
  if(s_len == 1 && s[0] != ' '){
    return s;
  }
  if(s[0] != ' ' && s[s_len - 1] != ' ') {
    return s;
  }
  char *new_start = s;
  char *new_end = s + s_len -1;
  while(&new_start >= &new_end){
    if(*new_start != ' ' && *new_end != ' '){
      break;
    }
    if (*new_start == ' '){
      ++new_start;
    }
    if (*new_end == ' ') {
      *new_end = '\0';
      --new_end;
    }
  }
  if(&new_end > &new_start){
    return NULL;
  }

  return new_start;

}

char *trim_quotes(char *s){
  if (s == NULL || *s == '\0') {
    return NULL;
  }
  int s_len = strlen(s);
  if(s_len == 1 && (s[0] == '\"' || s[0] == '\'')){
    s[0] = '\0';
    return NULL;
  }
  char c1 = s[0];
  char c2 = s[s_len - 1];
  if( (c1 == '\"' && c2 == '\"')  || (c1 == '\'' && c2 == '\'') ){
    s[s_len - 1] = '\0';
    ++s;
    --s_len;
  }
  //TODO: maybe check for errors like mismatch quotes or incomplete quote marks
  return s;

}

char *trim_white_space_and_quotes(char *s){
  s = trim_white_space(s);
  s = trim_quotes(s);
  return s;
}

char *get_str_cpy(const char *str){
  if (str == NULL || *str == '\0') {
    return NULL;
  }
  int len = strlen(str) + 1;
  char *new_str_cpy = malloc(len*sizeof(char));
  new_str_cpy = strcpy(new_str_cpy, str);
  new_str_cpy[len - 1] = '\0';
  return new_str_cpy;
}

/************************* END_HELPERS ****************************************/


void free_element(struct element *e){
  if (e == NULL)
    return;


  //char **list = e->list;
  generic_free_list((void**) e->list, e->len_list);

  int i = 0;
  int c_len = e->len_children;
  while (i < c_len){
    if (e->children[i]){
      free_element(e->children[i]);
      e->children[i] = NULL;
    }
    ++i;
  }


  if (e->children)
    free(e->children);

  if (e->name)
    free(e->name);

  if (e->value)
    free(e->value);


  e->name  = NULL;
  e->value = NULL;
  e->list = NULL;
  e->children = NULL;

  free(e);
  e = NULL;
}

void free_element_list(struct element **elist, int len){
  if(elist == NULL)
    return;

  int i = 0;
  while(i < len){
    if(elist[i]){
      free_element(elist[i]);
      elist[i] = NULL;
    }
    ++i;
  }
  if(elist)
    free(elist);

  elist = NULL;
}

void free_yl_parser(struct yl_parser *yl){
  if(!yl){
    return;
  }
  free_element_list(yl->root_elements, yl->len);
  yl->root_elements = NULL;
  yl->len = 0;
  free(yl);
}

char *get_comment_and_check_valid(char *str, const char comment_sym){

  //TODO: just use strchr or memchr
  char *comment_ptr = strchr(str, comment_sym);
  if(!comment_ptr) {
    return NULL;
  }

  int comment_idx = comment_ptr - str;
  int len = strlen(str);

  char has_single_quote_on_left = 0;
  char has_double_quote_on_left = 0;
  char has_single_quote_on_right = 0;
  char has_double_quote_on_right = 0;

  int idx = comment_idx;
  while(idx >= 0){
    if(str[idx] == '\'') ++has_single_quote_on_left;
    if(str[idx] == '\"') ++has_double_quote_on_left;
    --idx;
  }
  idx = comment_idx;
  while(idx < len){
    if(str[idx] == '\'') ++has_single_quote_on_right;
    if(str[idx] == '\"') ++has_double_quote_on_right;
    ++idx;
  }
  char ignore_line = 1;
  if(has_single_quote_on_left%2 == 1 || has_double_quote_on_left%2 ==1){
    if(has_single_quote_on_right %2 == 1)
      ignore_line = 0;
    if(ignore_line && has_double_quote_on_right %2 == 1)
      ignore_line = 0;
  }
  if(ignore_line)
    return comment_ptr;
    //str[comment_idx] = '\0';

  return NULL;
}

char *get_clean_line(char *line){

  if(line == NULL || line[0] == '\0') {
    return NULL;
  }

  //remove trailing new line if present and terminate string at that point
  line[strcspn(line, "\r\n")] = '\0';



  //TODO: finish
  char *comment_ptr = get_comment_and_check_valid(line, '#');
  if(comment_ptr) *comment_ptr = 0;
  // int comment_idx = strcspn(line, "#" );
  // int len = strlen(line);
  // if(comment_idx != len){
  //   char has_single_quote_on_left = 0;
  //   char has_double_quote_on_left = 0;
  //   char has_single_quote_on_right = 0;
  //   char has_double_quote_on_right = 0;
  //
  //   int idx = comment_idx;
  //   while(idx >= 0){
  //     if(line[idx] == '\'') ++has_single_quote_on_left;
  //     if(line[idx] == '\"') ++has_double_quote_on_left;
  //     --idx;
  //   }
  //   idx = comment_idx;
  //   while(idx < len){
  //     if(line[idx] == '\'') ++has_single_quote_on_right;
  //     if(line[idx] == '\"') ++has_double_quote_on_right;
  //     ++idx;
  //   }
  //   char ignore_line = 1;
  //   if(has_single_quote_on_left%2 == 1 || has_double_quote_on_left%2 ==1){
  //     if(has_single_quote_on_right %2 == 1)
  //       ignore_line = 0;
  //     if(ignore_line && has_double_quote_on_right %2 == 1)
  //       ignore_line = 0;
  //   }
  //   if(ignore_line)
  //     line[comment_idx] = '\0';
  // }

  line = trim_white_space(line);

  if(line == NULL || line[0] == '\0') {
    return NULL;
  }

  return line;
}

struct element *init_element(){
  struct element *e;
  e = malloc(sizeof(struct element));
  e->nspace = 0;
  e->line_num = -1;
  //e->children_nspace = -1;
  e->len_children = 0;
  e->len_list = 0;
  e->name = NULL;
  e->value = NULL;
  e->parent = NULL;
  e->children = NULL;
  e->list = NULL;
  return e;
}

void add_root_elem(struct root_elems *re, struct element *new_root){
  if (re == NULL || new_root == NULL){
    return;
  }
  if(re->len == 0){
    re->nspace = new_root->nspace;
  }
  re->elems = (struct element**)
  generic_add_to_list((void**)re->elems, new_root, re->len);
  re->len++;
}

struct element *find_parent(struct parser_info *pi, int test_nspace) {
  struct root_elems *re = pi->re;

  if(re == NULL || re->len <= 0 || test_nspace == re->nspace) {
    return NULL; //means current element is a root element or is the first root
  }
  struct element *par = re->elems[re->len -1];
  if(test_nspace < re->nspace) {
    //remember to free any items held
    fprintf(stderr, "In line %d: Element or item cannot be at a level higher than a root element\n", pi->cur_line_num);
    pi->err++; // let the caller decide what to do
    return NULL;
    //exit(-1);
  }

  struct element *last_par_child = NULL;
  int c_len = 0;
  while(test_nspace > par->nspace) {
    c_len = par->len_children;
    if(c_len == 0 ) {
      break;
    }
    if(c_len > 0){
      last_par_child = par->children[c_len - 1];
      if(last_par_child->nspace == test_nspace ) {
        break;
      }
    }
    par = last_par_child;

  }

  if(c_len > 0 && par->children[c_len-1]->nspace != test_nspace) {
    fprintf(stderr, "In line %d: No suitable parent found for element or item with indent level %d\n", pi->cur_line_num, test_nspace);
    pi->err++; // let the caller decide what to do.
    return NULL;
    //exit(-1);
  }
  // at this point either par has no children thus we are the first child
  // or par has children and cur_spaces == the children num of spaces, means
  // that we are one of its children.
  return par;

}

void clear_line_cache(struct parser_info *pi){
  struct root_elems *re = pi->re;
  if(re == NULL || pi->len_cache <= 0 || pi->err > 0) {
    return;
  }

  struct element *parent = find_parent(pi, pi->nspace_line_cache);

  if(parent == NULL) {
    fprintf(stderr, "In line %d: anonymous lists not allowed. List items must have a parent\n", pi->cur_line_num);
    pi->err++;
    return;
  }


  parent->list = move_or_concat_lists(parent->list, pi->list_cache,
                                      parent->len_list, pi->len_cache);
  parent->len_list += pi->len_cache;
  if(pi->list_cache != parent->list){
    free(pi->list_cache); //shallow free, list content is being used
  }
  pi->list_cache = NULL;
  pi->len_cache = 0;
  pi->nspace_line_cache = 0;
}

struct element *parse_line_and_get_elem(struct parser_info *pi){
  if(pi == NULL){
    return NULL;
  }


  struct element *new_elem = NULL;

  pi->cur_line_num++;
  int cur_line_num = pi->cur_line_num;


  char *dirty_line = pi->line_buf;

  //TODO: what if there are tabs?
  char *line = get_clean_line(dirty_line);
  //get num white space before trimming it
  if(line == NULL){
    return NULL;
  }

  //get_clean_line() trims all white space so check dirty_line instead
  int nspaces = get_leading_nspaces(dirty_line);
  pi->cur_nspace = nspaces;




  // 0=not a list, 1 = list type1 ("- ..."), 2 = list type2 ("a: [1,2,3]")
  char is_list_type = (line[0] == '-') ? 1 : 0;

  if (is_list_type == 1) {
    ++line;
    line = trim_white_space_and_quotes(line);
    if(line == NULL || line[0] == '\0'){
      return NULL;
    }
    if(pi->nspace_line_cache == 0){
      pi->nspace_line_cache = nspaces;
    }

    if(nspaces < pi->nspace_line_cache){
      // we are at the start of a new list that belongs to a different parent
      clear_line_cache(pi);
      pi->nspace_line_cache = nspaces;
    }
    if(nspaces > pi->nspace_line_cache){
      //roll up list items with indent level >= to the previous list level
      nspaces = pi->nspace_line_cache;
    }

    char *list_item = get_str_cpy(line);

    pi->list_cache = (char**) generic_add_to_list((void**) pi->list_cache,
                                                  list_item, pi->len_cache);
    pi->len_cache++;

    return NULL;
  }

  if(pi->len_cache > 0 ){
    if(nspaces > pi->nspace_line_cache){
      //a list item cannot have any children elements
      fprintf(stderr, "In line %d: A list item cant have children\n",
              pi->cur_line_num);
      pi->err++;
      return NULL;
    } else {
      clear_line_cache(pi);
    }
  }



  int elem_sep_sym_idx = strcspn(line, ":");

  if(elem_sep_sym_idx <= 0){
    fprintf(stderr, "In line %d: Found ':' but no element name. An element must have a name followd by a ':'\n", pi->cur_line_num);
    pi->err++;
    return NULL;
  }
  if(line[elem_sep_sym_idx] != ':'){
    fprintf(stderr, "In line %d: Could not find ':'. An element must have a name followd by a ':'\n", pi->cur_line_num);
    pi->err++;
    return NULL;
  }
  line[elem_sep_sym_idx] = '\0';
  line = trim_white_space_and_quotes(line);

  new_elem = init_element();
  new_elem->nspace = nspaces;
  new_elem->line_num = cur_line_num;

  new_elem->name = get_str_cpy(line);


  line += elem_sep_sym_idx + 1;
  line = trim_white_space_and_quotes(line);
  //TODO: if type2 list item is in quotes "[a,b, c]" then its not a list
  if(line == NULL || line[0] == '\0'){
    return new_elem;
  }

  int line_len = strlen(line);

  char c1  = line[0];
  char c2  = line[line_len - 1];
  if (c1 == '[' && c2 == ']'){
    is_list_type = 2;

    line[line_len - 1] = '\0';
    ++line;
    --line_len;
    line = trim_white_space(line);
    if(line == NULL || line[0] == '\0'){ //empty list '[]'
      return new_elem;
    }

    char **list = NULL;
    int lcount = 0;

    char *token = strtok(line, ",");
    while(token){
      token = trim_white_space_and_quotes(token);
      char *list_item = get_str_cpy(token);
      list = (char**)
      generic_add_to_list((void **)list, list_item, lcount);
      ++lcount;
      token = strtok(NULL, ",");
    }
    new_elem->list = list;
    new_elem->len_list = lcount;

  } else {

    new_elem->value = get_str_cpy(line);

  }

  return new_elem;
}


void get_elements(FILE *fin, struct parser_info *pi){

  if(pi == NULL || pi->re == NULL || pi->err > 0) {
    return;
  }

  struct root_elems *re = pi->re;

  struct element *new_elem = NULL;
  while(new_elem == NULL){
    pi->cur_fpos = ftell(fin);

    //char line_buf[MAX_LINE_LEN];
    if(!fgets(pi->line_buf, MAX_LINE_LEN, fin)){
      return;
    }

    new_elem = parse_line_and_get_elem(pi);
    if(pi->err > 0) {
      free_element(new_elem);
      return;
    }
  }


  int cur_nspace = new_elem->nspace;
  struct element *parent = find_parent(pi, cur_nspace);
  if(pi->err > 0) {
    free_element(new_elem);
    return;
  }

  if (parent == NULL || cur_nspace == re->nspace){
    //clear_line_cache(pi);
    add_root_elem(re, new_elem);
    get_elements(fin, pi);
    // if(feof(fin) != 0)
    //   get_elements(fin, re, new_elem, list_buf);
    return;
  }


  new_elem->parent = parent;

  int c_count = parent->len_children;
  struct element **par_children = parent->children;

  parent->children = (struct element**)
  generic_add_to_list((void**)par_children, new_elem, c_count);
  parent->len_children++;



  get_elements(fin, pi);


}


struct yl_parser *parse_yaml_like_file(const char *file_path) {


  struct yl_parser *yl = NULL;

  FILE *fin = fopen(file_path, "r");

  if (!fin) {
    perror("ylfp: Error opening input file");
    fprintf(stderr, "ylfp: Error opening input file: '%s'", file_path);
    return NULL;
  }


  struct root_elems *re = malloc(sizeof(struct root_elems));
  re->elems = NULL;
  re->len = 0;
  re->nspace = 0;

  char line_buf[MAX_LINE_LEN];
  struct parser_info pi = {0,0,0, line_buf, NULL,0,0,re,0};

  get_elements(fin, &pi);
  clear_line_cache(&pi);

  if(pi.err > 0) {
    goto done;
  }

  if(fclose(fin) != 0){
    perror("ylfp: Error closing input file" );
    fprintf(stderr, "ylfp: Error closing input file: '%s'", file_path);
    goto done;
  }

  if(re && re->elems){
    yl = malloc(sizeof(struct yl_parser));
    yl->root_elements = re->elems;
    yl->len = re->len;
    free(re); // shallow free
    re = NULL;
    printf("ylfp: Finished parsing file '%s'\n", file_path);
  }

done:
  if(pi.list_cache){
    generic_free_list((void**)pi.list_cache, pi.len_cache);
  }
  if(re){
    if(yl || pi.err > 0){
      //only do a deep free of 're' if 'yl' is not null or there was an error
      free_element_list(re->elems, re->len);
    }
    //otherwise, do a shallow free
    free(re);
  }
  return yl;
}



/************************* API_FUNCTIONS **************************************/
struct element *
ylp_get_element_by_nametreestr_from_elem(const struct element *root, const char *nametreestr){

  if(!root || !nametreestr || *nametreestr == '\0'){
    return NULL;
  }
  char name_tree_buf[strlen(nametreestr) + 1];
  name_tree_buf[strlen(nametreestr)] = 0;
  char *name_tree_ptr = strcpy(name_tree_buf, nametreestr);

  name_tree_ptr = trim_white_space_and_quotes(name_tree_buf);

  struct element **cur_elem_set = root->children;
  int cur_elem_set_len = root->len_children;

  struct element *res = NULL;
  char *token = strtok(name_tree_ptr, ".");

  while(token && cur_elem_set){
    char found = 0;
    for(int i = 0; i < cur_elem_set_len; ++i){
      char *elem_name = cur_elem_set[i]->name;
      if(strcasecmp(token, elem_name) == 0){
        res = cur_elem_set[i];
        found = 1;
        break;
      }
    }
    if(found == 0){
      return NULL;
    }
    cur_elem_set = res->children;
    cur_elem_set_len = res->len_children;
    found = 0;
    token = strtok(NULL, ".");
  }

  return res;

}

struct element *
ylp_get_element_by_nametreestr(const struct yl_parser *ylp, const char *nametreestr){

  if(!ylp || !nametreestr){
    return NULL;
  }
  char name_tree_buf[strlen(nametreestr) + 1];
  name_tree_buf[strlen(nametreestr)] = 0;
  char *name_tree_ptr = strcpy(name_tree_buf, nametreestr);

  name_tree_ptr = trim_white_space_and_quotes(name_tree_buf);

  struct element **cur_elem_set = ylp->root_elements;
  int cur_elem_set_len = ylp->len;

  struct element *res = NULL;
  char *token = strtok(name_tree_ptr, ".");

  while(token && cur_elem_set){
    char found = 0;
    for(int i = 0; i < cur_elem_set_len; ++i){
      char *elem_name = cur_elem_set[i]->name;
      if(strcasecmp(token, elem_name) == 0){
        res = cur_elem_set[i];
        found = 1;
        break;
      }
    }
    if(found == 0){
      return NULL;
    }
    cur_elem_set = res->children;
    cur_elem_set_len = res->len_children;
    found = 0;
    token = strtok(NULL, ".");
  }

  return res;

}

// EXAMPLE
// int main(int argc, char *argv[]){
//
//
//   if (argc != 2) {
//     fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
//     exit(EXIT_FAILURE);
//   }
//
//
//   const char *in_path = argv[1];
//
//   struct yl_parser *ylp = parse_yaml_like_file(in_path);
//   if(!ylp){
//     fprintf(stderr, "Could not parse YAML like file. Exiting\n");
//     return EXIT_FAILURE;
//   }
//
//   free_yl_parser(ylp);
//
//   return EXIT_SUCCESS;
// }
