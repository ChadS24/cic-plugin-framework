#include <stdio.h>
int main(void)
{
    FILE *f = fopen("/tmp/cfw-exec-demo.ok", "w");
    if (!f) return 1;
    fputs("Demo exec OK\n", f);
    puts("Demo exec OK");
    return fclose(f) != 0;
}
