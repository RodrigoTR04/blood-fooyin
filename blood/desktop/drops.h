// What `pointer.c` and `drops.c` know of each other.
#include <stdint.h>

struct wl_proxy;
typedef void (*any_function)(void);

void fy_wake(void);
// Whether the window is on X.
int fy_on_x(void);
void fy_pointer_enter_as(void *surface, int32_t x, int32_t y);
void fy_pointer_move_as(uint32_t time, int32_t x, int32_t y);
void fy_pointer_leave_as(void);
void fy_let_go(void);
int fy_pressed(uint32_t *serial, void **surface);
// When the button that's held was pressed, on X, or 0.
uint32_t fy_pressed_x(void);
int fy_add_listener(struct wl_proxy *proxy, any_function *listener, void *data);

any_function *fy_drops_listen(struct wl_proxy *proxy, const char *kind, any_function *listener);
void fy_drops_window(void *connection, uint32_t id);
void fy_drops_maximise(void *connection, uint32_t id);
int32_t fy_drops_width(void);
int fy_drops_event(void *connection, uint8_t *event);

// Pictures on the clipboard: puts them there, asks for one, and what comes of both, on Wayland.
int fy_offer_pictures(const char *const *names, int count);
int fy_take_picture(void);
void fy_picture_send(const char *kind, int32_t fd);
void fy_picture_read(int fd);
int fy_picture_better(const char *kind, const char *than);
// The last press or release of a button, which taking the clipboard has to name.
uint32_t fy_last_serial(void);
