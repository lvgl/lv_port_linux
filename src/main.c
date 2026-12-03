#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lvgl/lvgl.h>

#if LV_BUILD_DEMOS
    #include <lv_demos.h>
#endif /*LV_BUILD_DEMOS*/

#if LV_BUILD_EXAMPLES
    #include <lv_examples.h>
#endif /*LV_BUILD_EXAMPLES*/

#ifdef CONFIG_LV_USE_DEMO_TRUCK
    #include <lv_demo_truck.h>
#endif /*CONFIG_LV_USE_DEMO_TRUCK*/

#if HAS_UI
    /* Header exported by the LVGL Editor into the ui/ folder */
    #include "ui.h"
#endif /*HAS_UI*/

/* UI resolution, set in project.defconfig by the LVGL Editor */
#ifndef CONFIG_UI_HOR_RES
    #define CONFIG_UI_HOR_RES 800
#endif
#ifndef CONFIG_UI_VER_RES
    #define CONFIG_UI_VER_RES 480
#endif

#define STR_(x) #x
#define STR(x)  STR_(x)

#include "lib/driver_backends.h"
#include "lib/simulator_util.h"
#include "lib/simulator_settings.h"

/* Internal functions */
static void configure_simulator(int argc, char ** argv);
static void print_lvgl_version(void);
static void print_usage(void);

/* contains the name of the selected backend if user
 * has specified one on the command line */
static char * selected_backend;

/* Global simulator settings, defined in lv_linux_backend.c */
extern simulator_settings_t settings;


/**
 * @brief Print LVGL version
 */
static void print_lvgl_version(void)
{
    fprintf(stdout, "%d.%d.%d-%s\n",
            LVGL_VERSION_MAJOR,
            LVGL_VERSION_MINOR,
            LVGL_VERSION_PATCH,
            LVGL_VERSION_INFO);
}

/**
 * @brief Print usage information
 */
static void print_usage(void)
{
    fprintf(stdout,
            "\nlvglsim [-V] [-B] [-f] [-m] [-b backend_name] [-W window_width] [-H window_height] [-R rotation]\n\n");
    fprintf(stdout, "-V print LVGL version\n");
    fprintf(stdout, "-B list supported backends\n");
    fprintf(stdout, "-f fullscreen\n");
    fprintf(stdout, "-m maximize\n");
}

/**
 * @brief Configure simulator
 * @description process arguments received by the program to select
 * appropriate options
 * @param argc the count of arguments in argv
 * @param argv The arguments
 */
static void configure_simulator(int argc, char ** argv)
{
    int opt = 0;

    selected_backend = NULL;
    driver_backends_register();

    const char * env_w = getenv("LV_SIM_WINDOW_WIDTH");
    const char * env_h = getenv("LV_SIM_WINDOW_HEIGHT");
    /* Default values */
    settings.window_width = atoi(env_w ? env_w : STR(CONFIG_UI_HOR_RES));
    settings.window_height = atoi(env_h ? env_h : STR(CONFIG_UI_VER_RES));

    /* Parse the command-line options. */
    while((opt = getopt(argc, argv, "b:fmW:H:R:BVh")) != -1) {
        switch(opt) {
            case 'h':
                print_usage();
                exit(EXIT_SUCCESS);
                break;
            case 'V':
                print_lvgl_version();
                exit(EXIT_SUCCESS);
                break;
            case 'B':
                driver_backends_print_supported();
                exit(EXIT_SUCCESS);
                break;
            case 'b':
                if(driver_backends_is_supported(optarg) == 0) {
                    die("error no such backend: %s\n", optarg);
                }
                selected_backend = strdup(optarg);
                break;
            case 'f':
                settings.fullscreen = true;
                break;
            case 'm':
                settings.maximize = true;
                break;
            case 'W':
                settings.window_width = atoi(optarg);
                break;
            case 'H':
                settings.window_height = atoi(optarg);
                break;
            case 'R':
                switch(atoi(optarg)) {
                    case 0:
                        settings.rotation = LV_DISPLAY_ROTATION_0;
                        break;
                    case 90:
                        settings.rotation = LV_DISPLAY_ROTATION_90;
                        break;
                    case 180:
                        settings.rotation = LV_DISPLAY_ROTATION_180;
                        break;
                    case 270:
                        settings.rotation = LV_DISPLAY_ROTATION_270;
                        break;
                    default:
                        LV_LOG_WARN("Invalid rotation angle. Valid angles are {0, 90, 180, 270}");
                        break;
                }
                break;
            case ':':
                print_usage();
                die("Option -%c requires an argument.\n", optopt);
                break;
            case '?':
                print_usage();
                die("Unknown option -%c.\n", optopt);
        }
    }
}

/**
 * @brief entry point
 * @description start a demo
 * @param argc the count of arguments in argv
 * @param argv The arguments
 */
int main(int argc, char ** argv)
{

    configure_simulator(argc, argv);

    /* Initialize LVGL. */
    lv_init();

    /* Initialize the configured backend */
    if(driver_backends_init_backend(selected_backend) == -1) {
        die("Failed to initialize display backend");
    }
    if(settings.rotation) {
#if LV_USE_DRAW_NANOVG && LV_DRAW_TRANSFORM_USE_MATRIX
        lv_display_set_matrix_rotation(NULL, true);
#endif
        lv_display_set_rotation(NULL, settings.rotation);
    }

    /* Enable for EVDEV support */
#if LV_USE_EVDEV
    if(driver_backends_init_backend("EVDEV") == -1) {
        die("Failed to initialize evdev");
    }
#endif

#if HAS_UI
    /* Initialize the UI exported from the LVGL Editor. "A:ui" is where the
     * file-based assets are, relative to the working directory. Then load one
     * of your screens, e.g. lv_screen_load(home_create()); */
    ui_init("A:ui");
#elif defined(CONFIG_LV_USE_DEMO_TRUCK)
    const char * assets_path = getenv("LV_LINUX_3D_PATH");
    if(!assets_path) {
        assets_path = "3d";
    }
    lv_demo_truck(assets_path);
#elif LV_USE_DEMO_GLTF
    const char * model_path = getenv("LV_LINUX_3D_MODEL_PATH");
    if(!model_path) {
        model_path = "3d/lvgl_logo.glb";
    }
    lv_demo_gltf(model_path);
#elif LV_USE_DEMO_BENCHMARK
    /*Run benchmark*/
    lv_demo_benchmark();
#elif LV_USE_DEMO_WIDGETS
    /*Create a Demo*/
    lv_demo_widgets();
    lv_demo_widgets_start_slideshow();
#else
    lv_obj_t * label = lv_label_create(lv_screen_active());
    lv_label_set_text_static(label, "Demos not enabled, create your own ui in `src/main.c`");
    lv_obj_center(label);
#endif /*LV_BUILD_DEMOS*/

    while(1) {
        uint32_t ms = lv_timer_handler();
        if(ms == LV_NO_TIMER_READY) {
            ms = LV_DEF_REFR_PERIOD;
        }
        usleep(ms * 1000);
    }

    return 0;
}
