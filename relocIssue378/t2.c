
static int s(int x) { return x * 3; }
int f(int x) { return s(x) + 1; }
int g(int y) { int a[4] = {y, y+1, y+2, y+3}; return f(a[y & 3]) * 2; }
int h(int z) { return g(z) - f(z); }
