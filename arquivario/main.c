#include <stdio.h>
#include <unistd.h>
int main(void){FILE*f=fopen("/dados/cadastros.txt","a");if(f)fclose(f);for(;;)sleep(3600);}
