#include <stdio.h>
#include <string.h>

int pass_good (char *buf) {
  if (buf[0] == 's' && buf[1] == 'e' && buf[2] == 'c' && buf[3] == 'r' &&
      buf[4] == 'e' && buf[5] == 't') return 1;
      
  return 0;
}

int main () {
  char buf[1024];
  
  printf ("Super Secret System (S3)\n");
  printf ("(c) Pico\n\n");

  printf ("Passwd: ");
  fgets (buf, 1024, stdin);
  if (pass_good (buf)) {
    printf ("Access Granted\nPress any key to continue...\n");
    getchar();
  } else {
    printf ("Access Denied\nPress any key to continue...\n");
    getchar();
  }
}
