/*  ll.c object to test libdwarf  with */
extern int ext(int);
int work(int a, int b) { 
int x = a * b; x = ext(x); int y = x + a; y = ext(y); 
return y + b; }
