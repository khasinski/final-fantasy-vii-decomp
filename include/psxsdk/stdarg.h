#ifndef STDARG_H
#define STDARG_H

typedef char* va_list;

// Every argument takes a multiple of 4 bytes.
#define __va_size(type) (((sizeof(type) + 3) / 4) * 4)
#define va_start(ap, last) ((ap) = (va_list)&(last) + __va_size(last))
#define va_arg(ap, type) ((ap) += __va_size(type), *(type*)((ap) - __va_size(type)))
#define va_end(ap)

#endif
