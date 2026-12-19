#include "simple_logger.h"

#include "light.h"

extern int __DEBUG;

typedef struct
{
	Uint32		light_count;
	LightUBO*	light_list;
}LightSystem;

static LightSystem light_system = { 0 };

void light_system_close();

void light_system_init()
{
	if (light_system.light_count != 0) {
		slog("cannot initialize light system, already initialized");
		return;
	}
	light_system.light_list = gfc_allocate_array(sizeof(LightUBO), MAX_LIGHTS);
	if (!light_system.light_list) {
		slog("failed to allocate global light list for %i lights", MAX_LIGHTS);
		return;
	}
	light_system.light_count = MAX_LIGHTS;

	if (__DEBUG)slog("light system initialized");
	atexit(light_system_close);
}

void light_system_close()
{
	if (light_system.light_list) {
		free(light_system.light_list);
		light_system.light_list = NULL;
	}
	memset(&light_system, 0, sizeof(LightSystem));
	if (__DEBUG)slog("light system closed");
}

LightUBO* light_new(GFC_Vector4D lightPosition, GFC_Vector4D lightColor, float lightIntensity, float lightRadius)
{
	int i;
	for (i = 0; i < light_system.light_count; i++)
	{
		if (!light_system.light_list[i].inUse)
		{
			light_system.light_list[i].inUse = 1;
			light_system.light_list[i].lightPosition = lightPosition;
			light_system.light_list[i].lightColor = lightColor;
			light_system.light_list[i].lightIntensity = lightIntensity;
			light_system.light_list[i].lightRadius = lightRadius;
			return &light_system.light_list[i];
		}
	}
	slog("no free slots for new lights");
	return NULL;
}

void light_free(LightUBO* self)
{
	if (!self)
	{
		slog("cannot free an light that doesnt exist");
		return;
	}
	self->inUse = 0;
}

LightUBO* light_get_LightUBO_list()
{
	return light_system.light_list;
}