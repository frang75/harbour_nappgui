/* Form embedded layout */

#include "fembed.h"
#include <core/dbind.h>

/*---------------------------------------------------------------------------*/

FEmbed *fembed_create(void)
{
    return dbind_create(FEmbed);
}

/*---------------------------------------------------------------------------*/

void fembed_destroy(FEmbed **embed)
{
    dbind_destroy(embed, FEmbed);
}
