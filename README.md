
[//]: # README.md
[//]: # Author: Elwin Cabrera
[//]: # Created: Mar 11, 2026
[//]: # Last update: Mar 11, 2026
[comment]: <> 
[//]: <>

# A *YAML* Like File Parser

This program parses a configuration file with YAML like syntax. To be clear the 
file this program parses is not a YAML file but, does take a lot of inspiration 
from the YAML syntax and thus the file has very similar structure to that of a 
true YAML file.

This program does not output anything meaningful. The purpose of this program is
to take in a structured file and encode it in a way that other programs can
easily use. Thus, the goal of this project is to create a library that other
programs can use to facilitate the parsing of a configuration file.


---

## Rules and syntax:

1.White space and new lines matter.

2.*Elements*: an element is the basic unit of this this syntax. An element is 
defined by an element name followed by ':'. An element can either be a 
sub, parent, or root element. A sub element can have zero or more sub elements
(i.e be a parent) but, must be child of a parent element. A parent element can
have zero or more sub elements and can also be a root element. A root element
cannot have a parent but can have sub elements.

- An element can be empty.
- An element name can have quotes but, the quotes must surround the whole name.
- If element name does not have quotes, the element name cant have spaces.
- An element can hold a value, a list, have sub elements, or all three.
- The number of white space required to be considered a root element is
determined by the number of white space of the first element found in the file.
- Sub elements must be placed in new line and have at least 1 or more white
space character(s) than the parent element.

Examples ...

```
valid_empty_element:

"valid element name":

valid_non_empty_element: some value

"valid_element_quoted_name": "some other value, but with quotes this time"

THIS IS INVALID:
  sub_elem: sub elem value 
```

3.*The first element sets the tone*: The number of white space needed to be
considered a child of a parent element is determined by the number of white
space of the first child element. Additionally, the number of white space
required to be considered a root element is determined by the number of white
space of the first element found in the file.

```
parent:  #parent element ( and root element)
  sub_elem1: im a child of parent
  sub_elem2: "im also a child of parent"
    sub_sub_elem3: 'im a child of sub_elem2'
 sub_elem4: "INVALID: IM NOT A CHILD OF ANYTHING OR A ROOT ELEMENT"
```

4.Lists

There are two main ways you can specify a list. The first way is by
having a comma separated set of strings or words within `[ ]` brackets like 

```
element: [each, word, that, is, separated, by, a, comma, is, a, list, item]
```
or by listing each item on a new line. lists started this way must start with
the `-` symbol and be in its own line, for example.

```
element:
  - list item 1.
  - list item 2.
  - another list item.
```

No anonymous list are allowed therefore a list must have a parent and that
parent is the owner and holds the list.


5.Value Types

Currently there are only two types of values. Strings and lists. A list is just
a collection of strings. Everything else (numbers, floats, boolean, ect.) are
treated as strings whether or not they are within quotes.

>Look in [test/valid-formats](test/valid-formats) and
[test/invalid-formats](test/invalid-formats) for a concrete set of examples.



## Build and Use

Run `make` or `make lib` to make the library to be used.
The library files should be located in the `build/bin` directories.

To use in your project just call the 
`parse_yaml_like_file(const char *file_path)` method. The method should return
a pointer to a `struct yl_parser` that contains a list of `struct element` and
its length. Each `struct element` is a essentially a tree node that contains a
list of other `struct element`. However, if calling the method was unsuccessful
then it will return NULL. The programmer is responsible for freeing this
structure by calling  `free_yl_parser(struct *yl_parser)`.

To find an element in this tree structure you have two methods you can call. The
first method is `ylp_get_element_by_nametreestr_from_elem(...)` it takes
in a `struct element` as a starting point and a 'nametree' string. The second
method is `ylp_get_element_by_nametreestr(...)` which take in a
`struct yl_parser` and a 'nametree' string. Both methods return an element if
found else NULL.


A 'nametree' string is just a way of representing the tree in string format. lets
say you have this.

```
parent:
  child:
    sub-child: value
```
and want to get sub-child. you would do "parent.child.sub-child".


## Notes

While working on this project I realized there is an alternative way of writing
these types of configuration files. This type of configuration file is just a 
tree structure and by putting each element (or node) of the tree in a new line
it introduces coding complexity when parsing. I think that a way to keep the
file simple while reducing coding complexity is to specify each node of the tree
in the same line and using a non newline delimiter such as '.' to represent going
one level deep within the previous node. I believe that the TOML configuration
file does something like this and it might just be my next project.


