#include "simple_logger.h"

#include "gfc_color.h"
#include "gfc_input.h"
#include "gfc_vector.h"

#include "gf2d_font.h"

#include "widget.h"


extern int __DEBUG;

typedef struct
{
	Uint32 active_widget_index;
	Uint32 widget_max;
	Uint32 widget_count;
	Widget* widget_list;

}WidgetSystem;

static WidgetSystem widget_system = { 0 };

void widget_system_close();



void widget_system_init(Uint32 max_widgets)
{
	if (widget_system.widget_max != 0) {
		slog("cannot initialize widget system, already initialized");
		return;
	}
	if (!max_widgets)
	{
		slog("cannot initialize widget system for Zero widgets");
		return;
	}
	widget_system.widget_list = gfc_allocate_array(sizeof(Widget), max_widgets);
	if (!widget_system.widget_list) {
		slog("failed to allocate global widget list for %i widgets", max_widgets);
		return;
	}
	widget_system.widget_max = max_widgets;
	if (__DEBUG)slog("widget system initialized");
	atexit(widget_system_close);
}

void widget_system_close()
{
	widget_system_clear_all();
	if (widget_system.widget_list) {
		free(widget_system.widget_list);
		widget_system.widget_list = NULL;
	}
	memset(&widget_system, 0, sizeof(WidgetSystem));
	if (__DEBUG)slog("widget system closed");
}

void widget_new(const char* name, float window_x_pos, float window_y_pos, const char* text_content, void (*on_select)()) 
{
	Widget* widget;

	if (widget_system.widget_count >= widget_system.widget_max)
	{
		slog("widget_list is full, cannot add more widgets");
		return;
	}
	widget = &widget_system.widget_list[widget_system.widget_count];

	gfc_line_cpy(widget->name, name);
	gfc_line_cpy(widget->text_content, text_content);

	widget->window_x_pos = window_x_pos;
	widget->window_y_pos = window_y_pos;

	widget->on_select = on_select;

	widget->_inuse = 1;

	widget_system.widget_count++;
}

void widget_clear(Widget* widget)
{
	if (!widget)
	{
		return;
	}

	memset(widget, 0, sizeof(Widget));
}

void widget_system_clear_all()
{
	int i;
	if (!widget_system.widget_list)
	{
		slog("cannot clear widgets from nonexistent widget_list");
		return;
	}

	for (i = 0; i < widget_system.widget_count; i++)
	{
		if (widget_system.widget_list[i]._inuse)
		{
			widget_clear(&widget_system.widget_list[i]);
		}
	}

	widget_system.widget_count = 0;
	widget_system.active_widget_index = 0;
}

void widget_system_update_all()
{
	Widget* widget;
	int count = widget_system.widget_count;

	if (!count)
	{
		return;
	}

	if (gfc_input_command_pressed("item_down"))
	{
		widget_system.active_widget_index = (widget_system.active_widget_index + 1) % count;
	}

	if (gfc_input_command_pressed("item_up"))
	{
		widget_system.active_widget_index = (widget_system.active_widget_index + count - 1) % count;
	}

	widget = &widget_system.widget_list[widget_system.active_widget_index];

	if (gfc_input_command_pressed("enter") && widget->on_select)
	{
		widget->on_select();
	}
}

void widget_system_draw_all()
{
	int i;
	GFC_Color color;
	Widget* widget;
	for (i = 0; i < widget_system.widget_count; i++)
	{
		widget = &widget_system.widget_list[i];
		color = GFC_COLOR_WHITE;
		if (i == widget_system.active_widget_index)
		{
			color = GFC_COLOR_RED;
			gf2d_font_draw_line_tag(">", FT_H1, color, gfc_vector2d(widget->window_x_pos - 40, widget->window_y_pos));
		}
		gf2d_font_draw_line_tag(widget->text_content, FT_H1, color, gfc_vector2d(widget->window_x_pos, widget->window_y_pos));
	}
}