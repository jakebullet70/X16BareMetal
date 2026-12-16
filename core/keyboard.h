#include <stdbool.h> // X16BM

// X16BM: Queues a key press or release for the SMC. keynum is an X16 key number; 0 is ignored.
void handle_keyboard(bool down, int keynum);
