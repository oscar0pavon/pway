#ifndef PWAY_LOG_H
#define PWAY_LOG_H

#include <stdio.h>
#include <stdlib.h>

//progress messages, which can hold what was copied, only show with PE_DEBUG set,
//as in pengine. what went wrong always shows
#define PWAY_DEBUG_LOG(...)                                                    \
  do {                                                                         \
    if (getenv("PE_DEBUG"))                                                    \
      printf(__VA_ARGS__);                                                     \
  } while (0)

#endif
