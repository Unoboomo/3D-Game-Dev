#ifndef __LIGHT_H__
#define __LIGHT_H__

#include "gfc_vector.h"

#define MAX_LIGHTS 16
typedef struct
{
    GFC_Vector4D    lightPosition;
    GFC_Vector4D    lightColor;

    float           lightIntensity;
    float           lightRadius;
    int             inUse;
    int             padding;
}LightUBO;


/**
 * @brief initialize the internal management system for lights, auto-cleaned up on program exit
 */
void light_system_init();

/**
 * @brief get a pointer to a free light
 * @param
 * @note this provides a pointer to a initialized light, no other work is done
 * @return NULL on error or an empty light otherwise
 */
LightUBO* light_new(GFC_Vector4D lightPosition, GFC_Vector4D lightColor, float lightIntensity, float lightRadius);

/**
* @brief free a previously created light after it is no longer needed
* @param *self a pointer to the light to free
*/
void light_free(LightUBO* self);

/**
 * @brief get the list of lightUBOs from the light manager
 */
LightUBO* light_get_LightUBO_list();

#endif