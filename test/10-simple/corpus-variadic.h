#define CALL(fmt, ...) printf(fmt, __VA_ARGS__)
#define CALL0(fmt, ...) printf(fmt , ##__VA_ARGS__)
CALL("%d", 1);
CALL0("hi");
