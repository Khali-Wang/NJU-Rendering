#ifndef NJU_CUSTOM_SHADOW_INCLUDED
#define NJU_CUSTOM_SHADOW_INCLUDED
TEXTURE2D(_ShadowMap);
float4x4 _LightVPMatrix;
float _CustomShadowBias;

float CustomShadow(float3 positionWS)
{

    float4 positionLightClip = mul(_LightVPMatrix, float4(positionWS, 1.0));

    float3 positionLightNDC = positionLightClip.xyz / positionLightClip.w;

    float2 shadowUV = positionLightNDC.xy * 0.5 + 0.5;

    #if UNITY_UV_STARTS_AT_TOP
        shadowUV.y = 1.0 - shadowUV.y;
    #endif

    if (any(shadowUV < 0.0) || any(shadowUV > 1.0)) return 1.0;
    float currentDepth = positionLightNDC.z;
    #if defined(SHADER_API_GLCORE) || defined(SHADER_API_GLES) || defined(SHADER_API_GLES3)
        currentDepth = currentDepth * 0.5 + 0.5;
    #endif
    float shadowMapDepth = SAMPLE_TEXTURE2D(_ShadowMap, sampler_LinearClamp, shadowUV).r;
    #if defined(UNITY_REVERSED_Z)
        return currentDepth + _CustomShadowBias < shadowMapDepth ? 0.0 : 1.0;
    #else
        return currentDepth - _CustomShadowBias > shadowMapDepth ? 0.0 : 1.0;
    #endif
}
#endif
