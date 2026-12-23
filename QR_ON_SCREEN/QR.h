#ifndef QR_H
#define QR_H
 
#include <stdbool.h>
 
/* Called once per module. x,y = 0..28, dark = true for a black module.
 * Order of calls is NOT defined. Quiet zone is not included. */
typedef void (*QR_Pixel_Callback)(void *data, int x, int y, bool dark);
 
/* Returns false (and calls nothing) if text does not fit version 3 at the
 * lowest error-correction level (L). Otherwise picks the highest level
 * (H, Q, M, L) that still fits, emits all modules and returns true. */
bool generate_QR_Code(unsigned char *text, QR_Pixel_Callback Callback, void *data);
 
#endif
 