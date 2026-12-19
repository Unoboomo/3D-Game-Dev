#ifndef __WIDGET_H__
#define __WIDGET_H__

#include "gfc_types.h"
#include "gfc_text.h"

typedef struct {
    GFC_TextLine    name;
    int             window_x_pos;
    int             window_y_pos;
    GFC_TextLine    text_content;
    void            (*on_select)();
    int             _inuse;
} Widget;

void widget_system_init(Uint32 max_widgets);

void widget_new(const char* name, float window_x_pos, float window_y_pos, const char* text_content, void (*on_select)());

void widget_clear(Widget* widget);

void widget_system_clear_all();

void widget_system_update_all();

void widget_system_draw_all();
#endif
