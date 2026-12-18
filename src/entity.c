#include "simple_logger.h"

#include "gfc_config_def.h"
#include "gfc_config.h"

#include "utils.h"
#include "level.h"
#include "item.h"
#include "world.h"
#include "time.h"

#include "entity.h"

#define GAME_FRAMES_PER_SECOND 60.0f
#define GAME_FRAME_DELAY (1.0f / GAME_FRAMES_PER_SECOND)

extern int __DEBUG;

typedef struct
{
	Uint32 entity_count;
	Entity* entity_list;
	float	animation_timer;
	int		entity_animate_this_frame;
}EntitySystem;

static EntitySystem entity_system = { 0 };

void entity_system_close();

void entity_system_run_animation();

Entity* entity_initialize(Uint32 entity_system_index);

void entity_load_animation_frame_list(Entity* self, SJson* animation_frame_list);

void entity_free_animation_frame_list(Entity* self);

/**
 * @brief check if entities should animate this frame
 * @return 1 if yes, 0 otherwise
 */
int entity_check_animate_this_frame();

void entity_update(Entity* self);

void entity_think(Entity* self);

EntityTeamType entity_team_from_str(const char* str);

void entity_system_init(Uint32 max_entities)
{
	if (entity_system.entity_count != 0) {
		slog("cannot initialize entity system, already initialized");
		return;
	}
	if (!max_entities)
	{
		slog("cannot initialize entity system for Zero entities");
		return;
	}
	entity_system.entity_list = gfc_allocate_array(sizeof(Entity), max_entities);
	if (!entity_system.entity_list) {
		slog("failed to allocate global entity list for %i entities", max_entities);
		return;
	}
	entity_system.entity_count = max_entities;
	entity_system.animation_timer = 0;
	entity_system.entity_animate_this_frame = 0;
	if (__DEBUG)slog("entity system initialized");
	atexit(entity_system_close);
}

void entity_system_close()
{
	entity_system_free_all();
	if (entity_system.entity_list) {
		free(entity_system.entity_list);
		entity_system.entity_list = NULL;
	}
	memset(&entity_system, 0, sizeof(EntitySystem));
	if (__DEBUG)slog("entity system closed");
}

void entity_system_run_animation()
{
	entity_system.entity_animate_this_frame = 0;
	entity_system.animation_timer += time_get_scaled_delta();
	if (entity_system.animation_timer > GAME_FRAME_DELAY)
	{
		entity_system.animation_timer -= GAME_FRAME_DELAY;
		entity_system.entity_animate_this_frame = 1;
	}
}

Entity* entity_new()
{
	int i;
	for (i = 0; i < entity_system.entity_count; i++)
	{
		if (!entity_system.entity_list[i]._inuse)
		{
			return entity_initialize(i);
		}
	}
	slog("entity_new: no free slots for new entities");
	return NULL;
}

Entity* entity_initialize(Uint32 entity_system_index)
{
	//boiler plate initilization goes here
	entity_system.entity_list[entity_system_index]._inuse = 1;
	entity_system.entity_list[entity_system_index].scale = gfc_vector3d(1, 1, 1);
	entity_system.entity_list[entity_system_index].color_mod = GFC_COLOR_WHITE;

	return &entity_system.entity_list[entity_system_index];
}

void entity_load_animation_frame_list(Entity* self, SJson* animation_frame_list)
{
	int count, i;
	const char* str;
	Model* model;

	if (!self)
	{
		slog("cannot load animation frame list for nonexistent entity");
		return;
	}
	if (!animation_frame_list)
	{
		slog("cannot load animation frame list from nonexistent SJson list");
		return;
	}
	count = sj_array_get_count(animation_frame_list);
	if (count <= 0)
	{
		slog("cannot load 0 length animation frame list");
		return;
	}
	self->animation_frame_list = gfc_list_new();
	if (!self->animation_frame_list)
	{
		slog("failed to create animation frame list for entity %s", self->name);
		return;
	}

	for (i = 0; i < count; i++)
	{
		str = sj_get_string_value(sj_array_get_nth(animation_frame_list, i));
		if (str)
		{
			model = model_load(str);
			if (!model)
			{
				slog("failed to load animation frame %d for entity %s", i, self->name);
			}
			else
			{
				gfc_list_append(self->animation_frame_list, model);
			}
		}
	}
}

Entity* entity_spawn_from_def(const char* entityName, GFC_Vector3D position)
{
	const char* str;
	SJson* list;
	SJson* entityDef;
	Entity* self;
	GFC_Color color_mod;
	if (!entityName)
	{
		slog("cannot spawn entity with no provided name");
		return NULL;
	}
	entityDef = gfc_config_def_get_by_name("entities", entityName);
	if (!entityDef)
	{
		slog("cannot load entity def with name %s", entityName);
		return NULL;
	}
	self = entity_new();
	if (!self)
	{
		slog("failed to create entity for %s", entityName);
		return NULL;
	}
	str = sj_object_get_string(entityDef, "model");
	if (str)
	{
		self->model = model_load(str);
		if (!self->model)
		{
			slog("failed to load model %s for entity %s", str, entityName);
			entity_free(self);
			return NULL;
		}
	}

	str = sj_object_get_string(entityDef, "name");
	if (str) {
		gfc_line_cpy(self->name, str);
	}

	list = sj_object_get_value(entityDef, "animation_frame_list");
	if (list)
	{
		entity_load_animation_frame_list(self, list);
		self->animation_frame_current_index = 0;
	}

	if (!sj_object_get_int(entityDef, "game_frames_per_animation_frame", &self->game_frames_per_animation_frame))
	{
		self->game_frames_per_animation_frame = 10;
	}

	self->bounds = gfc_box_from_config(sj_object_get_value(entityDef, "bounds"));
	if (!sj_object_get_vector3d(entityDef, "scale", &(self->scale)))
	{
		self->scale = gfc_vector3d(1, 1, 1);
	}
	utils_scale_box(self->scale, &(self->bounds));

	str = sj_object_get_string(entityDef, "team");
	self->team = entity_team_from_str(str);


	if (self->team == ETT_item)
	{
		self->touch = item_get_touch_function_by_name(self->name);
	}
	if (self->team == ETT_world_collider || self->team == ETT_world_trigger)
	{
		self->touch = world_get_touch_function_by_name(self->name);
	}

	color_mod = sj_object_get_color(entityDef, "color");
	self->color_mod = color_mod;

	self->game_frame_count = 0;
	
	self->position = position;

	return self;
}

void entity_free_animation_frame_list(Entity* self)
{
	int i, c;
	Model* model;
	if (!self)
	{
		return;
	}
	if (self->animation_frame_list)
	{
		c = gfc_list_get_count(self->animation_frame_list);
		for (i = 0; i < c; i++)
		{
			model = gfc_list_get_nth(self->animation_frame_list, i);
			if (!model)
			{
				continue;
			}
			model_free(model);
		}
		gfc_list_delete(self->animation_frame_list);
	}
}

void entity_free(Entity* self)
{
	if (!self)
	{
		slog("cannot free an entity that doesnt exist");
		return;
	}
	if (!self->_inuse)
	{
		slog("cannot free an entity that is not in use");
		return;
	}

	if (self->free)
	{
		self->free(self);
	}
	if (self->model)
	{
		model_free(self->model);
	}
	if (self->animation_frame_list)
	{
		entity_free_animation_frame_list(self);
	}
	memset(self, 0, sizeof(Entity));
}

int entity_check_animate_this_frame()
{
	return entity_system.entity_animate_this_frame;
}

void entity_step_animation(Entity* self)
{
	int count;

	if (!self)
	{
		return;
	}
	if (!self->animation_frame_list)
	{
		return;
	}

	count = gfc_list_get_count(self->animation_frame_list);
	if (count <= 0 || self->game_frames_per_animation_frame <= 0)
	{
		return;
	}
	
	if (!entity_check_animate_this_frame())
	{
		return;
	}

	self->game_frame_count++;
	if (self->game_frame_count >= self->game_frames_per_animation_frame)
	{
		self->game_frame_count = 0;
		self->animation_frame_current_index = (self->animation_frame_current_index + 1) % count;
	}
}

void entity_update(Entity* self)
{
	if (!self)
	{
		slog("cannot update an entity that doesnt exist");
		return;
	}
	if (!self->_inuse)
	{
		slog("cannot update an entity that is not in use");
		return;
	}
	if (self->update)
	{
		if (self->update(self))
		{
			return;
		}
	}
	//generic updating goes here

	//generic idle animation, entity specific animation in entity update function
	entity_step_animation(self);
}

void entity_think(Entity* self)
{
	if (!self)
	{
		slog("cannot think an entity that doesnt exist");
		return;
	}
	if (!self->_inuse)
	{
		slog("cannot think an entity that is not in use");
		return;
	}
	if (self->think)
	{
		if (self->think(self))
		{
			return;
		}
	}
	//generic thinking goes here
}

void entity_queue_render(Entity* self)
{
	Model* model = NULL;
	if (!self)
	{
		slog("cannot update an entity that doesnt exist");
		return;
	}
	if (!self->_inuse)
	{
		slog("cannot update an entity that is not in use");
		return;
	}
	if (self->draw)
	{
		if (self->draw(self)) //if we want to draw using our own draw, return 1
		{
			return;
		}
	}
	if (self->animation_frame_list)
	{
		model = gfc_list_get_nth(self->animation_frame_list, self->animation_frame_current_index);
	}
	if (!model)
	{
		model = self->model;
	}
	gfc_matrix4_from_vectors(self->mat, self->position, self->rotation, self->scale);
	model_queue_render(model, self->mat, self->color_mod);
}

void entity_system_free_all() 
{
	int i;
	if (!entity_system.entity_list)
	{
		slog("cannot free entities from nonexistent entity_system.entity_list");
		return;
	}

	for (i = 0; i < entity_system.entity_count; i++)
	{
		if (entity_system.entity_list[i]._inuse)
		{
			entity_free(&entity_system.entity_list[i]);
		}
	}
}

void entity_system_update_all()
{
	int i;
	if (!entity_system.entity_list)
	{
		slog("cannot update entities from nonexistent entity_system.entity_list");
		return;
	}

	entity_system_run_animation();

	for (i = 0; i < entity_system.entity_count; i++)
	{
		if (!entity_system.entity_list[i]._inuse)
		{
			continue;
		}
		entity_update(&entity_system.entity_list[i]);
	}
}

void entity_system_think_all()
{
	int i;
	if (!entity_system.entity_list)
	{
		slog("cannot think entities from nonexistent entity_system.entity_list");
		return;
	}

	for (i = 0; i < entity_system.entity_count; i++)
	{
		if (!entity_system.entity_list[i]._inuse)
		{
			continue;
		}
		entity_think(&entity_system.entity_list[i]);
	}
}

void entity_system_queue_render_all()
{
	int i;
	if (!entity_system.entity_list)
	{
		slog("cannot render entities from nonexistent entity_system.entity_list");
		return;
	}

	for (i = 0; i < entity_system.entity_count; i++)
	{
		if (!entity_system.entity_list[i]._inuse)
		{
			continue;
		}
		entity_queue_render(&entity_system.entity_list[i]);
	}
}

Uint8 entity_collision_other(Entity* self, Entity* other, GFC_Vector3D* min_translation)
{
	//	BOX_COLLISION_NONE = 0,
	//	BOX_COLLISION_POS_X = 1 << 0,
	//	BOX_COLLISION_POS_Y = 1 << 1,
	//	BOX_COLLISION_POS_Z = 1 << 2,
	//	BOX_COLLISION_NEG_X = 1 << 3,
	//	BOX_COLLISION_NEG_Y = 1 << 4,
	//	BOX_COLLISION_NEG_Z = 1 << 5,
	//	BOX_COLLISION_ERROR = 1 << 6,

	GFC_Box a, b;

	if ((!self) || (!other))
	{
		return BOX_COLLISION_ERROR;
	}
	a = self->bounds;
	b = other->bounds;
	gfc_vector3d_add(a, a, self->position);
	gfc_vector3d_add(b, b, other->position);
	return utils_box_overlap(a, b, min_translation);
}

Uint8 entity_level_bounds_check(Entity* self, GFC_Vector3D offset, GFC_Vector3D* min_translation_vec)
{
	//	LEVEL_BOUNDS_NONE = 0,
	//	LEVEL_BOUNDS_POS_X = 1 << 0,
	//	LEVEL_BOUNDS_POS_Y = 1 << 1,
	//	LEVEL_BOUNDS_POS_Z = 1 << 2,
	//	LEVEL_BOUNDS_NEG_X = 1 << 3,
	//	LEVEL_BOUNDS_NEG_Y = 1 << 4,
	//	LEVEL_BOUNDS_NEG_Z = 1 << 5,
	//	LEVEL_BOUNDS_ERROR = 1 << 6,

	GFC_Box aabb;
	if (!self)
	{
		return LEVEL_BOUNDS_ERROR;
	}

	aabb = self->bounds;
	gfc_vector3d_add(aabb, self->bounds, self->position);
	gfc_vector3d_add(aabb, aabb, offset);
	return level_bounds_check(level_get_the(), aabb, min_translation_vec);
}

Uint8 entity_level_bounds_enforce(Entity* self)
{
	GFC_Vector3D temp = { 0 };
	Uint8 bitmask;

	bitmask = entity_level_bounds_check(self, gfc_vector3d(0, 0, 0), &temp);

	if (bitmask && !(bitmask & LEVEL_BOUNDS_ERROR))
	{
		if ((bitmask & LEVEL_BOUNDS_POS_X) && (self->velocity.x > 0))
		{
			self->velocity.x = 0;
		}
		else if ((bitmask & LEVEL_BOUNDS_NEG_X) && (self->velocity.x < 0))
		{
			self->velocity.x = 0;
		}
		if ((bitmask & LEVEL_BOUNDS_POS_Y) && (self->velocity.y > 0))
		{
			self->velocity.y = 0;
		}
		else if ((bitmask & LEVEL_BOUNDS_NEG_Y) && (self->velocity.y < 0))
		{
			self->velocity.y = 0;
		}
		if ((bitmask & LEVEL_BOUNDS_POS_Z) && (self->velocity.z > 0))
		{
			self->velocity.z = 0;
		}
		else if ((bitmask & LEVEL_BOUNDS_NEG_Z) && (self->velocity.z < 0))
		{
			self->velocity.z = 0;
		}
		gfc_vector3d_add(self->position, self->position, temp);
	}

	return bitmask;
}

Uint8 entity_check_team(Entity* self, EntityTeamType team) {
	if (!self) {
		return ETT_none;
	}
	return self->team & team;
}

EntityTeamType entity_team_from_str(const char* str)
{
	if (!str)
	{
		return ETT_none;
	}
	if (strcmp(str, "player") == 0)
	{
		return ETT_player;
	}
	if (strcmp(str, "enemy") == 0)
	{
		return ETT_enemy;
	}
	if (strcmp(str, "item") == 0)
	{
		return ETT_item;
	}
	if (strcmp(str, "world_collider") == 0)
	{
		return ETT_world_collider;
	}
	if (strcmp(str, "world_trigger") == 0)
	{
		return ETT_world_trigger;
	}
	return ETT_none;
}

void entity_collide_all(Entity* self)
{
	int i;
	Entity* other;
	GFC_Vector3D min_translation, other_min_translation;
	Uint8 bitmask, other_bitmask;
	if (!self || !self->_inuse)
	{
		return;
	}

	for (i = 0; i < entity_system.entity_count; i++)
	{


		other = &entity_system.entity_list[i];
		if (!other->_inuse || self == other)
		{
			continue;
		}


		//if on the same team, dont collide (for now)
		if (entity_check_team(self, other->team))
		{ 
			continue;
		}

		//if (entity_check_layer()) {}

		//do collision check
		bitmask = entity_collision_other(self, other, &min_translation);
		if (bitmask && !(bitmask & BOX_COLLISION_ERROR)) //we had a collision;
		{
			if (self->touch)
			{
				self->touch(self, other, bitmask, min_translation);
			}
			if (!self->_inuse)
			{
				return;
			}

			if (other->_inuse && other->touch)
			{
				other_bitmask = utils_invert_bitmask(bitmask);
				gfc_vector3d_negate(other_min_translation, min_translation);
				other->touch(other, self, other_bitmask, other_min_translation);
			}
			if (!other->_inuse)
			{
				continue;
			}

			//its a world collision, treat it as such
			if (entity_check_team(other, ETT_world_collider))
			{
				//first, move self out of other entity
				gfc_vector3d_add(self->position, self->position, min_translation);

				//we collided in the x direction
				if ((bitmask & BOX_COLLISION_POS_X) && self->velocity.x > 0)
				{
					self->velocity.x = 0;
					self->acceleration.x = 0;

					//wall run shennanigans
				}
				else if ((bitmask & BOX_COLLISION_NEG_X) && self->velocity.x < 0)
				{
					self->velocity.x = 0;
					self->acceleration.x = 0;

					//wall run shennaniganss
				}
				if ((bitmask & BOX_COLLISION_POS_Y) && self->velocity.y > 0)
				{
					self->velocity.y = 0;
					self->acceleration.y = 0;

					//wall run shennanigans
				}
				else if ((bitmask & BOX_COLLISION_NEG_Y) && self->velocity.y < 0)
				{
					self->velocity.y = 0;
					self->acceleration.y = 0;

					//wall run shennaniganss
				}
				if ((bitmask & BOX_COLLISION_POS_Z) && self->velocity.z > 0) // we hit the top of our head
				{
					self->velocity.z = 0;
					self->acceleration.z = 0;
					self->grounded = 0;
				}
				if ((bitmask & BOX_COLLISION_NEG_Z) && self->velocity.z <= 0) // we hit our feet
				{
					self->velocity.z = 0;
					self->acceleration.z = 0;
					self->grounded = 1;
				}
			}
		}
		else if (bitmask & BOX_COLLISION_ERROR)
		{
			slog("collision error between %s and %s", self->name, other->name);
		}
	}
}
