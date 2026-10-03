#include "mouse.h"

#include <linux/input.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "cursor_shape_protocol.h"
#include "pointer_constraints.h"
#include "relative_pointer.h"
#include "pway.h"
#include "wayland.h"

void pway_set_text_cursor(){
  //a compositor that does not offer the cursor shape protocol leaves this
  //NULL, and the request marshals straight through the proxy pointer
  if(!wayland.cursor_shape_device)
    return;

  wp_cursor_shape_device_v1_set_shape(wayland.cursor_shape_device, pway->mouse.last_input_serial,
      WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_TEXT);
}

void pway_set_default_cursor(){
  if(!wayland.cursor_shape_device)
    return;

  wp_cursor_shape_device_v1_set_shape(wayland.cursor_shape_device, pway->mouse.last_input_serial,
      WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_DEFAULT);
}

//wp_cursor_shape_manager_v1 is optional and swordfish, for one, does not
//advertise it. binding a request on the NULL proxy that leaves is a segfault
//inside libwayland-client, with no protocol error to read
void init_cursor_shape_protocol(){
  if(!wayland.cursor_shape_manager)
    return;

  wayland.cursor_shape_device =
    wp_cursor_shape_manager_v1_get_pointer(wayland.cursor_shape_manager,
        wayland.pointer);

}

static void relative_motion(void *data, struct zwp_relative_pointer_v1 *relative,
                            uint32_t time_high, uint32_t time_low,
                            wl_fixed_t dx, wl_fixed_t dy,
                            wl_fixed_t dx_unaccel, wl_fixed_t dy_unaccel) {
  pway->mouse_delta(wl_fixed_to_double(dx_unaccel), wl_fixed_to_double(dy_unaccel));
}

static const struct zwp_relative_pointer_v1_listener relative_pointer_listener = {
  .relative_motion = relative_motion,
};

//the compositor holds the pointer still while locked and sends only relative
//motion, so the cursor can not leave the window. no-op without the protocols
void pway_lock_pointer(){
  if(wayland.locked_pointer || !wayland.pointer_constraints ||
      !wayland.relative_pointer_manager)
    return;

  wayland.locked_pointer = zwp_pointer_constraints_v1_lock_pointer(
      wayland.pointer_constraints, wayland.wayland_surface, wayland.pointer, NULL,
      ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_ONESHOT);

  wayland.relative_pointer = zwp_relative_pointer_manager_v1_get_relative_pointer(
      wayland.relative_pointer_manager, wayland.pointer);
  zwp_relative_pointer_v1_add_listener(wayland.relative_pointer,
      &relative_pointer_listener, NULL);
}

void pway_unlock_pointer(){
  if(!wayland.locked_pointer)
    return;

  zwp_relative_pointer_v1_destroy(wayland.relative_pointer);
  zwp_locked_pointer_v1_destroy(wayland.locked_pointer);
  wayland.relative_pointer = NULL;
  wayland.locked_pointer = NULL;
}

static void pointer_handle_enter(void *data, struct wl_pointer *pointer,
                                 uint32_t serial, struct wl_surface *surface,
                                 wl_fixed_t sx, wl_fixed_t sy) {
    PWayland* term = data;

    //a click can land before any motion event does, so the position the
    //pointer entered at is the only thing that says which cell it is on
    pway->mouse.x = wl_fixed_to_double(sx);
    pway->mouse.y = wl_fixed_to_double(sy);
    pway->mouse.last_input_serial = serial;

    if(!wayland.cursor_shape_device)
      return;

    wp_cursor_shape_device_v1_set_shape(wayland.cursor_shape_device,
        serial, WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_DEFAULT);
}

static void pointer_handle_motion(void *data, struct wl_pointer *pointer,
                                  uint32_t time, wl_fixed_t sx, wl_fixed_t sy) {
  PWayland *term = data;
 
  pway->mouse.x = wl_fixed_to_double(sx);
  pway->mouse.y = wl_fixed_to_double(sy);

  pway->update_mouse();
 

}

void press_button(){

  if(pway->mouse.current_button){
    pway->mouse.current_button->pressed = true;
    pway->mouse.current_button->released = false;
  }

  pway->click();

}
bool pway_update_mouse_release_event = false;


void clean_mouse_buttons(){

  if(pway->mouse.current_button){
    if(!pway_update_mouse_release_event)
      pway_update_mouse_release_event = true;
    else {
      if(pway->mouse.current_button->released){
        pway->mouse.current_button->released = false;
        pway->mouse.current_button = NULL;
        pway_update_mouse_release_event = false;
      }
    }
  }
}

void release_mouse_button(){

  if(pway->mouse.current_button){
    
    pway->mouse.current_button->pressed = false;
    pway->mouse.current_button->released = true;

  }

  pway->click_release();

}

static void pointer_handle_button(void *data, struct wl_pointer *pointer,
                                  uint32_t serial, uint32_t time, 
                                  uint32_t button, uint32_t state) {

  pway->mouse.current_button = NULL;

  switch (button) {
      case BTN_LEFT:
                   pway->mouse.current_button = &pway->mouse.left_button; 
                   pway->mouse.current_button->id = 0;
                   break;
      case BTN_MIDDLE:  
                   pway->mouse.current_button = &pway->mouse.middle_button; 
                   pway->mouse.current_button->id = 1;
                   break;
      case BTN_RIGHT:
                   pway->mouse.current_button = &pway->mouse.right_button; 
                   pway->mouse.current_button->id = 2;
                   break;
      default:
                   pway->mouse.current_button = NULL;
  }

  if (state == WL_POINTER_BUTTON_STATE_PRESSED) {

    pway->mouse.last_input_serial = serial;


    press_button();


  }else{

    release_mouse_button();


    
  }
}

static void pointer_handle_axis(void *data, struct wl_pointer *pointer,
                                uint32_t time, uint32_t axis, wl_fixed_t value) {

  double scroll_delta = wl_fixed_to_double(value);

  if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL) {

    if(value < 0){
      
        pway->mouse.current_button = &pway->mouse.wheel_down;
        release_mouse_button();

      // if(!is_on_mouse_mode()){
      //  Arg new_arg;
      //  new_arg.f = -0.1f;
      //  kscrollup(&new_arg);
      // }
    }else if(value > 0){

      // if(!is_on_mouse_mode()){
      //   Arg new_arg;
      //   new_arg.f = -0.1f;
      //   kscrolldown(&new_arg);
      // }else{
        pway->mouse.current_button = &pway->mouse.wheel_up;
        release_mouse_button();
      //
      // }
    }

  }

}

static void pointer_handle_frame(void *data, struct wl_pointer *pointer) {
    // Grouped events complete; trigger redraw if needed
}

static void pointer_handle_leave(void *data, struct wl_pointer *pointer,
                                 uint32_t serial, struct wl_surface *surface) {}

static const struct wl_pointer_listener pointer_listener = {
    .enter = pointer_handle_enter,
    .leave = pointer_handle_leave,
    .motion = pointer_handle_motion,
    .button = pointer_handle_button,
    .axis = pointer_handle_axis,
    .frame = pointer_handle_frame,
};

void configure_mouse(void){

  wl_pointer_add_listener(wayland.pointer, &pointer_listener, &wayland);

  pway->mouse.wheel_up.id = 65;
  pway->mouse.wheel_down.id = 64;
  
  init_cursor_shape_protocol();
  
}
