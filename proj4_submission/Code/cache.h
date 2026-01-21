#ifndef __CACHE_H__
#define __CACHE_H__

#include <stdbool.h>

typedef struct cache {
  char* name;
  bool is_instant_num;
  bool is_getting_address;
  struct cache* next;
  struct cache* prev;
} cache_t;

void push_back_cache(cache_t* head, char* name, bool is_instant_num, bool is_getting_address);
void free_cache(cache_t* head);

#endif // __CACHE_H__