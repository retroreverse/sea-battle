/***************************************************************************
 *                                                                         *
 *   PRODUCT.C                                                             *
 *                                                                         *
 *   The product line of Sea Battle, with which the module presents         *
 *   itself.                                                               *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "seahost.h"
#include "sfalib.h"

/*
Shows "<name> v<label>" and the copyright line, with the year of today's
date, on the status screen.
*/
void show_product_line(            /* show the start-up line           */
                       char* name) /*   name of the module             */
{
  char* copyright;

  copyright = spr2("Copyright (c)%d Soft Arts Ltd.",
                   1980 + ((today() >> 9) & 127));
  usrnum = -1;
  shocst(spr2("%s v%s", name, reglabel()), copyright);
}
