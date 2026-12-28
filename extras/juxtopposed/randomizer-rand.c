/* The one function of the core that the shuffle helper needs (src/playlist/randomizer.c), for its own tests built
 * alone in extras/juxtopposed/ci/unit-tests.sh. */
#include <stdlib.h>

void vlc_rand_bytes(void *buf, size_t len);

void vlc_rand_bytes(void *buf, size_t len)
{
    unsigned char *p = buf;
    for (size_t i = 0; i < len; i++)
        p[i] = (unsigned char)rand();
}
