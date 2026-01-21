#include "cache.h"
#include <stdlib.h>

void push_back_cache(cache_t* head, char* name, bool is_instant_num, bool is_getting_address) {
  cache_t* tmp = head;
  while(tmp->next != NULL) {
    tmp = tmp->next;
  }
  tmp->next = (cache_t*)malloc(sizeof(cache_t));
  tmp->next->prev = tmp;
  tmp = tmp->next;
  tmp->name = name;
  tmp->is_instant_num = is_instant_num;
  tmp->is_getting_address = is_getting_address;
  tmp->next = NULL;
}

void free_cache(cache_t* head) {
  cache_t* tmp1 = head->next;
  cache_t* tmp2 = tmp1;
  while(tmp1 != NULL) {
    tmp2 = tmp1->next;
    free(tmp1);
    tmp1 = tmp2;
  }
  head->next = NULL;
}