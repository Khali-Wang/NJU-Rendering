using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;

public class ShadowmapGeneration : ScriptableRendererFeature
{
    class CustomRenderPass : ScriptableRenderPass
    {
        private const string shadowKeyWord = "_CUSTOM_SHADOW_ON";
        public override void Execute(ScriptableRenderContext context, ref RenderingData renderingData)
        {
            CommandBuffer cmd = CommandBufferPool.Get("Shadowmap Generation"); // get a cmd from CommandBufferPool
            cmd.Clear();
            var drawSettings = new DrawingSettings(new ShaderTagId("CustomShadowCaster"), new SortingSettings(renderingData.cameraData.camera) { criteria = SortingCriteria.CommonOpaque });
            var filterSettings = new FilteringSettings(RenderQueueRange.opaque);

            //use this line to enable CustomShadow logic
            cmd.EnableShaderKeyword(shadowKeyWord);

            Vector3 eye = new Vector3(1.25f, 4.64f, -5.28f);
            Vector3 forward = new Vector3(-0.32f, -0.77f, 0.56f);
            Vector3 up = new Vector3(-0.38f, 0.64f, 0.66f);
            // Match Unity's camera space and render-texture depth convention.
            var light = Matrix4x4.TRS(eye, Quaternion.LookRotation(forward, up), Vector3.one);
            Matrix4x4 view = Matrix4x4.Scale(new Vector3(1, 1, -1)) * light.inverse;
            Matrix4x4 projection = GL.GetGPUProjectionMatrix(
                Matrix4x4.Ortho(-4, 4, -4, 4, 0.0001f, 50f), true);
            var LightVPMatrix = projection * view;
            cmd.SetGlobalMatrix("_LightVPMatrix", LightVPMatrix);
            cmd.SetGlobalFloat("_CustomShadowBias", 0.0001f);

            cmd.SetGlobalTexture(m_ShadowmapTexHandle.name, m_ShadowmapTexHandle);

            // Submit the light transform before issuing the caster draw.
            context.ExecuteCommandBuffer(cmd);
            context.DrawRenderers(renderingData.cullResults, ref drawSettings, ref filterSettings);
            cmd.Clear();
            CommandBufferPool.Release(cmd);
        }

        private RTHandle m_ShadowmapTexHandle; // Shadowmap 指针

        public void SetRTHandles(ref RTHandle tex)
        {
            m_ShadowmapTexHandle = tex;
        }

        public override void Configure(CommandBuffer cmd, RenderTextureDescriptor cameraTextureDescripor)
        {
            ConfigureTarget(m_ShadowmapTexHandle);
            ConfigureClear(ClearFlag.Depth , Color.clear);
        }
    }

    CustomRenderPass m_ScriptablePass;

    private RTHandle m_ShadowmapTexHandle; // Shadowmap指针
    private const string k_ShadowmapTexName = "_ShadowMap"; // Shadowmap在Shader中的引用名

    /// <inheritdoc/>
    public override void Create()
    {
        m_ScriptablePass = new CustomRenderPass();

        // Configures where the render pass should be injected.
        m_ScriptablePass.renderPassEvent = RenderPassEvent.BeforeRenderingShadows;
    }

    // Here you can inject one or multiple render passes in the renderer.
    // This method is called when setting up the renderer once per-camera.
    public override void AddRenderPasses(ScriptableRenderer renderer, ref RenderingData renderingData)
    {
        renderer.EnqueuePass(m_ScriptablePass);
    }

    public override void SetupRenderPasses(ScriptableRenderer renderer , in RenderingData renderingData){
        //Shadowmap RenderTexture
        var desc = new RenderTextureDescriptor(1024, 1024, RenderTextureFormat.Shadowmap ,24);
        RenderingUtils.ReAllocateIfNeeded(ref m_ShadowmapTexHandle , desc, FilterMode.Bilinear , TextureWrapMode.Clamp , name: k_ShadowmapTexName);
        // 将 Shadowmap 传 入 RenderPass
        m_ScriptablePass.SetRTHandles(ref m_ShadowmapTexHandle);
    }

    protected override void Dispose(bool disposing)
    {
        m_ShadowmapTexHandle?.Release();
        m_ShadowmapTexHandle = null;
        Shader.DisableKeyword("_CUSTOM_SHADOW_ON");
    }
}
