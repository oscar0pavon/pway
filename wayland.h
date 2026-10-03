#ifndef WAYLAND_H
#define WAYLAND_H

#include "xdg_protocol.h"
#include "cursor_shape_protocol.h"
#include "pointer_constraints.h"
#include "relative_pointer.h"

#include <stdbool.h>
#include <sys/poll.h>
#include <wayland-client-protocol.h>

typedef struct wl_buffer_listener BufferListener;
typedef struct xdg_surface_listener SurfaceListener;
typedef struct xdg_toplevel_listener WindowListener;
typedef struct wl_registry_listener RegistryListener;
typedef struct xdg_surface DesktopSurface;
typedef struct wl_registry Registry;
typedef struct wl_buffer Buffer;

typedef struct PWayland{
    struct wl_display *display;
    Registry *registry;
    struct wl_compositor *compositor;
    struct xdg_wm_base *desktop;
    struct wl_surface *wayland_surface;
    struct xdg_surface *desktop_surface;
    struct xdg_toplevel *window;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_keyboard *keyboard;
    struct wl_data_device_manager *data_device_manager;
    struct wl_data_device *data_device;
    struct wl_data_offer *active_data_offer;
    struct wp_cursor_shape_manager_v1 *cursor_shape_manager;
    struct wp_cursor_shape_device_v1 *cursor_shape_device;
    struct wl_shm *shm;
    struct zwp_pointer_constraints_v1 *pointer_constraints;
    struct zwp_relative_pointer_manager_v1 *relative_pointer_manager;
    struct zwp_relative_pointer_v1 *relative_pointer;
    struct zwp_locked_pointer_v1 *locked_pointer;
}PWayland;


extern PWayland wayland;


bool init_wayland(void);

#endif
