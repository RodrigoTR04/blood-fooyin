// What `pointer.c` and `drops.c` know of each other.
#include <stdint.h>

struct wl_proxy;
typedef void (*any_function)(void);

void fy_wake(void);
void fy_pointer_enter_as(void *surface, int32_t x, int32_t y);
void fy_pointer_move_as(uint32_t time, int32_t x, int32_t y);
void fy_pointer_leave_as(void);
void fy_let_go(void);
int fy_pressed(uint32_t *serial, void **surface);
int fy_add_listener(struct wl_proxy *proxy, any_function *listener, void *data);

any_function *fy_drops_listen(struct wl_proxy *proxy, const char *kind, any_function *listener);
void fy_drops_window(void *connection, uint32_t id);
int fy_drops_event(void *connection, uint8_t *event);
