#include <stdio.h>
#include <stdint.h>
extern const uint8_t spas_dflash[32768];
int main(int argc, char **argv) {
    if (argc != 2) return 2;
    FILE *f = fopen(argv[1],"rb");
    if (!f) return 2;
    for (unsigned i=0;i<32768;i++) {
        if (fgetc(f)!=spas_dflash[i]) {
            fprintf(stderr,"Mismatch at %04X\n",i);
            fclose(f);
            return 1;
        }
    }
    int extra=fgetc(f);
    int ok=extra==EOF && !ferror(f);
    fclose(f);
    if (ok) puts("Compiled C array vs original image: 32768/32768 OK");
    return !ok;
}
