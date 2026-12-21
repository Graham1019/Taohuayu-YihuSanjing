#version 330 core
#ifdef GL_ARB_sample_shading
#extension GL_ARB_sample_shading : enable
#define SHOOT_MASK
#endif
#define GARDEN
#include "westSurface.glsl"
