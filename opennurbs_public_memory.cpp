// Copyright (c) 1993-2024 Robert McNeel & Associates. All rights reserved.
// OpenNURBS, Rhinoceros, and Rhino3D are registered trademarks of Robert
// McNeel & Associates.
//
// THIS SOFTWARE IS PROVIDED "AS IS" WITHOUT EXPRESS OR IMPLIED WARRANTY.
// ALL IMPLIED WARRANTIES OF FITNESS FOR ANY PARTICULAR PURPOSE AND OF
// MERCHANTABILITY ARE HEREBY DISCLAIMED.
//				
// For complete openNURBS copyright information see <http://www.opennurbs.org>.
//
////////////////////////////////////////////////////////////////

#include "opennurbs.h"

#if !defined(ON_COMPILING_OPENNURBS)
// This check is included in all opennurbs source .c and .cpp files to insure
// ON_COMPILING_OPENNURBS is defined when opennurbs source is compiled.
// When opennurbs source is being compiled, ON_COMPILING_OPENNURBS is defined 
// and the opennurbs .h files alter what is declared and how it is declared.
#error ON_COMPILING_OPENNURBS must be defined when compiling opennurbs
#endif

#if defined(OPENNURBS_IMPORTS)
#error opennurbs_public_memory.c must not be compiled with OPENNURBS_IMPORTS defined.
#endif


// Memory error handling: see the declaration of ON_memory_error_register_handler().
static ON_memory_error_handler ON_memory_error_handler_func = nullptr;

ON_memory_error_handler ON_memory_error_register_handler( ON_memory_error_handler f )
{
  ON_memory_error_handler oldf = ON_memory_error_handler_func;
  ON_memory_error_handler_func = f;
  return oldf;
}

void* onmalloc_forever(size_t sz)
{
  return onmalloc(sz);
}

void* onmalloc( size_t sz )
{
  void* p;
  p = (sz > 0) ? malloc(sz) : 0;
  if (nullptr == p && sz > 0 && nullptr != ON_memory_error_handler_func)
  {
    // memory allocation failure
    ON_memory_error_handler_func(0);
  }
  return p;
}

void* oncalloc( size_t num, size_t sz )
{
  void* p;
  p = (num > 0 && sz > 0) ? calloc(num,sz) : 0;
  if (nullptr == p && num > 0 && sz > 0 && nullptr != ON_memory_error_handler_func)
  {
    // memory allocation failure
    ON_memory_error_handler_func(0);
  }
  return p;
}

void onfree( void* memblock )
{
  if ( 0 != memblock )
    free(memblock);
}

void* onrealloc( void* memblock, size_t sz )
{
  if (0 == memblock)
    return onmalloc(sz);
  if (sz <= 0)
  {
    onfree(memblock);
    return 0;
  }
  void* p = realloc(memblock, sz);
  if (nullptr == p && nullptr != ON_memory_error_handler_func)
  {
    // memory allocation failure; memblock is still valid
    ON_memory_error_handler_func(0);
  }
  return p;
}

