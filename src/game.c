#include <SDL.h>            

#include "simple_json.h"
#include "simple_logger.h"

#include "gfc_input.h"
#include "gfc_config_def.h"
#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gfc_audio.h"
#include "gfc_string.h"
#include "gfc_actions.h"

#include "gf2d_sprite.h"
#include "gf2d_font.h"
#include "gf2d_actor.h"
#include "gf2d_mouse.h"

#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"

#include "gf3d_mesh.h"
#include "model.h"
#include "entity.h"
#include "item.h"
#include "player.h"
#include "level.h"
#include "time.h"
#include "mouse.h"
#include "light.h"
#include "sound.h"
#include "widget.h"

#include "game.h"

extern int __DEBUG;

static int _done = 0;
static Uint32 frame_delay = 4;
static float fps = 0;

void parse_arguments(int argc,char *argv[]);
void game_frame_delay();

void demo_update_lights(LightUBO* white_light, LightUBO* rainbow_light, float delta_time);


typedef struct
{
    GameState state;
}GameSystem;

static GameSystem game_system = { 0 };

static LightUBO*    white_light;
static LightUBO*    rainbow_light;
static Level*       level;
static float        delta_time;
int main(int argc,char *argv[])
{
    //local variables
    GFC_TextLine stamina_tracker;

    delta_time = 0;

    //initializtion    
    parse_arguments(argc,argv);
    //name of log file, should it be erased (0 overwrite, 1 append)
    init_logger("gf3d.log",0);
    slog("gf3d begin");
    //gfc init
    gfc_input_init("config/input.cfg");
    gfc_config_def_init();
    gfc_action_init(1024);
    //gf3d init
    gf3d_vgraphics_init("config/setup.cfg");
    gfc_sound_init_config("config/audio.cfg");
    gf2d_font_init("config/font.cfg");
    gf2d_actor_init(1000);
    gfc_config_def_load("config/mouse.cfg");
    gfc_config_def_load("defs/items.def");
    gfc_config_def_load("defs/entities.def");
    sound_system_init();
    entity_system_init(1000);
    mouse_system_init();
    time_system_init();
    widget_system_init(32);

    //game init
    srand(SDL_GetTicks());
    slog_sync();
    gf2d_mouse_load("actors/mouse.actor");

    
    game_to_title_screen();

    // main game loop    
    while(!_done)
    {
        time_frame_update();
        gfc_input_update();
        if (gfc_input_command_pressed("cancel"))
        {
            if (game_get_state() == GAME_PLAYING)
            {
                game_to_pause_menu();
            }
            else if (game_get_state() == GAME_PAUSED)
            {
                game_resume_from_paused();
            }
        }

        gf2d_mouse_update();
        gf2d_font_update();
        widget_system_update_all();
        //camera updates

        if (game_get_state() == GAME_PLAYING)
        {
            entity_system_think_all();
            entity_system_update_all();
            delta_time += time_get_scaled_delta();
            demo_update_lights(white_light, rainbow_light, delta_time);

            if (gfc_input_command_pressed("yes")) 
            {
                game_set_state(GAME_WON);
            }
            if (gfc_input_command_pressed("no"))  
            {
                game_set_state(GAME_LOST);
            }

            if (game_get_state() == GAME_WON) 
            {
                game_to_win_screen();
            }
            if (game_get_state() == GAME_LOST) 
            {
                game_to_lose_screen();
            }
        }

        gf3d_vgraphics_render_start();
                //3D draws
                if (game_get_state() != GAME_TITLE)
                {
                    level_queue_render(level);
                    entity_system_queue_render_all();
                }
                
                //2D draws
                if (game_get_state() == GAME_TITLE)
                {
                }
                
                if (game_get_state() == GAME_PAUSED)
                {
                    gf2d_font_draw_line_tag("Game is paused", FT_H1, GFC_COLOR_WHITE, gfc_vector2d(50, 50));
                }

                if (game_get_state() == GAME_WON)
                {
                    gf2d_font_draw_line_tag("You Win", FT_H1, GFC_COLOR_GREEN, gfc_vector2d(400, 200));
                }
                if (game_get_state() == GAME_LOST)
                {
                    gf2d_font_draw_line_tag("You Died", FT_H1, GFC_COLOR_RED, gfc_vector2d(400, 200));
                }

                //draw hud
                if (game_get_state() == GAME_PLAYING)
                {
                    gfc_line_sprintf(stamina_tracker, "Stamina: %.0f / %.0f", player_get_current_stamina(), player_get_max_stamina());
                    gf2d_font_draw_line_tag(stamina_tracker, FT_H1, GFC_COLOR_MAGENTA, gfc_vector2d(700, 10));
                }
                widget_system_draw_all();
                gf2d_mouse_draw();
        gf3d_vgraphics_render_end();
        if (gfc_input_command_down("exit"))
        {
            game_exit();
        }
        game_frame_delay();
    }    
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());    
    //cleanup
    slog("gf3d program end");
    exit(0);
    slog_sync();
    return 0;
}

//add new command line arguments here
void parse_arguments(int argc,char *argv[])
{
    int a;

    for (a = 1; a < argc;a++)
    {
        //shows additional debug stuff, may want to do this for a bit
        if (strcmp(argv[a],"--debug") == 0)
        {
            __DEBUG = 1;
        }
    }    
}

void game_frame_delay()
{
    Uint32 diff;
    static Uint32 now;
    static Uint32 then;
    then = now;
    slog_sync();// make sure logs get written when we have time to write it
    now = SDL_GetTicks();
    diff = (now - then);
    if (diff < frame_delay)
    {
        SDL_Delay(frame_delay - diff);
    }
    fps = 1000.0/MAX(SDL_GetTicks() - then,0.001);
//     slog("fps: %f",fps);
}

void game_set_state(GameState state)
{
    switch (state)
    {
        case GAME_TITLE:
            game_pause();
            break;
        case GAME_PLAYING:
            game_play();
            break;
        case GAME_PAUSED:
            game_pause();
            break;
        case GAME_WON:
            game_pause();
            break;
        case GAME_LOST:
            game_pause();
            break;
        default:
            slog("attempting to set game to invalid state");
            return;
    }
    game_system.state = state;
}

GameState game_get_state()
{
    return game_system.state;
}

void game_to_title_screen()
{
    widget_system_clear_all();
    widget_new("play", 400, 300, "Start Game", game_start);
    widget_new("exit", 400, 350, "Exit Game", game_exit);
    game_set_state(GAME_TITLE);
}

void game_start()
{
    widget_system_clear_all();

    level = level_load_from_file("levels/test_level.level");

    player_new(gfc_vector3d(0, 0, 50));

    entity_spawn_from_def("Cube1", gfc_vector3d(180, -180, 0));
    entity_spawn_from_def("Cube1", gfc_vector3d(180, -170, 10));
    entity_spawn_from_def("Wall1", gfc_vector3d(0, -190, 0));

    //world interactibles
    entity_spawn_from_def("Jump Refresh", gfc_vector3d(190, 190, 20));
    entity_spawn_from_def("Dash Refresh", gfc_vector3d(170, 190, 20));
    entity_spawn_from_def("Bounce Pad", gfc_vector3d(180, -150, 0));
    entity_spawn_from_def("Reduced Gravity Field", gfc_vector3d(-175, 175, 0));
    entity_spawn_from_def("Breakable Wall", gfc_vector3d(-150, 150, 0));
    entity_spawn_from_def("Goal Zone", gfc_vector3d(250, -250, 0));
    entity_spawn_from_def("Kill Zone", gfc_vector3d(-250, -250, 0));
    //upgrades
    entity_spawn_from_def("Max Jump Upgrade", gfc_vector3d(-175, 0, 0));
    entity_spawn_from_def("Max Dash Upgrade", gfc_vector3d(-175, 20, 0));
    entity_spawn_from_def("Max Stamina Upgrade", gfc_vector3d(-175, 40, 0));
    entity_spawn_from_def("Stamina Recovery Upgrade", gfc_vector3d(-175, 60, 0));
    entity_spawn_from_def("Air Control Upgrade", gfc_vector3d(-175, 80, 0));
    entity_spawn_from_def("Max Speed Upgrade", gfc_vector3d(-175, 100, 0));

    //lights
    white_light = light_new(gfc_vector4d(0, 0, 50, 1), gfc_vector4d(1, 1, 1, 1), 10, 150);
    rainbow_light = light_new(gfc_vector4d(0, -100, 50, 1), gfc_vector4d(1, 0, 0, 1), 10, 150);

    game_set_state(GAME_PLAYING);

}

void game_to_pause_menu()
{
    widget_system_clear_all();
    widget_new("resume", 400, 300, "Resume Game", game_resume_from_paused);
    widget_new("restart", 400, 350, "Restart Game", game_restart);
    widget_new("menu", 400, 400, "Exit to Title", game_end);
    widget_new("exit", 400, 450, "Exit to Desktop", game_exit);
    game_set_state(GAME_PAUSED);
}

void game_resume_from_paused()
{
    widget_system_clear_all();
    game_set_state(GAME_PLAYING);
}

void game_end()
{
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());

    light_free(white_light);
    light_free(rainbow_light);

    entity_system_free_all();
    
    level_free(level);

    white_light = NULL;
    rainbow_light = NULL;

    delta_time = 0;
    
    game_to_title_screen();
}

void game_to_win_screen()
{
    widget_system_clear_all();
    widget_new("restart", 400, 300, "Play Again", game_restart);
    widget_new("menu", 400, 350, "Exit to Title", game_end);
    widget_new("exit", 400, 400, "Exit to Desktop", game_exit);
}

void game_to_lose_screen()
{
    widget_system_clear_all();
    widget_new("restart", 400, 300, "Try Again", game_restart);
    widget_new("menu", 400, 350, "Exit to Title", game_end);
    widget_new("exit", 400, 400, "Exit to Desktop", game_exit);
}

void game_restart()
{
    game_end();
    game_start();
}

void game_exit()
{
    _done = 1;
}



void game_play()
{
    SDL_SetWindowGrab(gf3d_vgraphics_get_window(), SDL_TRUE);
    SDL_SetRelativeMouseMode(SDL_TRUE);
    if (!gf2d_mouse_hidden())
    {
        gf2d_mouse_hide();
    }
    SDL_GetRelativeMouseState(NULL, NULL);
    return;
}

void game_pause()
{
    int width, height;
    SDL_Window* win = gf3d_vgraphics_get_window();
    SDL_SetWindowGrab(win, SDL_FALSE);
    SDL_SetRelativeMouseMode(SDL_FALSE);
    SDL_GetWindowSize(win, &width, &height);
    SDL_WarpMouseInWindow(win, width / 2, height / 2);
    gf2d_mouse_update();
    if (gf2d_mouse_hidden())
    {
        gf2d_mouse_show();
    }
    return;
}

void demo_update_lights(LightUBO* white_light, LightUBO* rainbow_light, float delta_time)
{
    if (white_light)
    {
        white_light->lightPosition.x = sinf(delta_time) * 200;
    }

    if (rainbow_light)
    {
        rainbow_light->lightColor.x = sin(delta_time) * 0.5 + 0.5;
        rainbow_light->lightColor.y = sin(delta_time + (120 * GFC_DEGTORAD)) * 0.5 + 0.5;
        rainbow_light->lightColor.z = sin(delta_time + (240 * GFC_DEGTORAD)) * 0.5 + 0.5;
    }
}
/*eol@eof*/
