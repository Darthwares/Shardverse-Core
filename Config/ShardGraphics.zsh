# Launch-scoped Unreal commands. Keep the server independent of client quality.
# Apply the lighting method before the first world renders. ExecCmds runs
# after initial allocations, too late to prevent a startup Lumen spike.
shard_startup=()
case "${SHARD_QUALITY:-balanced}" in
 balanced|economy)
  # On Apple silicon these caches share physical memory with the host and editor.
  shard_textures=896
  shard_nanite=160
  shard_pages=1024
  if [[ "${SHARD_QUALITY:-balanced}" == economy ]]; then
    shard_textures=640
    shard_nanite=128
    shard_pages=768
  fi
  # Reserve less transient GPU space for Nanite culling on the 24 GB Mac.
  # These are per-pass ceilings. Check Nanite feedback before raising scene density.
  shard_culling='[SystemSettings]:r.Nanite.MaxNodes=524288,[SystemSettings]:r.Nanite.MaxCandidateClusters=4194304,[SystemSettings]:r.Nanite.MaxVisibleClusters=1048576'
  shard_startup=("-ini:Engine:$shard_culling,[/Script/Engine.RendererSettings]:r.DynamicGlobalIlluminationMethod=0,[/Script/Engine.RendererSettings]:r.ReflectionMethod=2,[SystemSettings]:r.Nanite.Streaming.StreamingPoolSize=$shard_nanite,[SystemSettings]:r.Shadow.Virtual.MaxPhysicalPages=$shard_pages,[TextureStreaming]:PoolSizeVRAMPercentage=0,[SystemSettings]:r.Streaming.PoolSize=$shard_textures,[SystemSettings]:rhi.Metal.ResourcePurgeInPool=1")
  shard_graphics='sg.ShadowQuality 2,sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.PostProcessQuality 2,sg.EffectsQuality 2,sg.AntiAliasingQuality 2,r.TSR.History.ScreenPercentage 100,r.ScreenPercentage 80,r.MotionBlurQuality 0,r.VolumetricFog.GridPixelSize 16,r.VolumetricFog.GridSizeZ 64,r.Shadow.Virtual.Enable 1,r.Shadow.MaxCSMResolution 1536,r.Shadow.CSM.MaxCascades 3,r.DistanceFieldAO 0,r.AmbientOcclusionLevels 1,r.Lumen.DiffuseIndirect.Allow 0,r.Lumen.Reflections.Allow 0,r.DynamicGlobalIlluminationMethod 0,r.ReflectionMethod 2,r.SSR.Quality 2,r.Nanite 1,t.MaxFPS 45'
  if [[ "${SHARD_QUALITY:-balanced}" == economy ]]; then
    shard_graphics+=',r.ScreenPercentage 66,r.SSR.Quality 0,r.VolumetricFog 0,r.Shadow.Virtual.ResolutionLodBiasDirectional 1,t.MaxFPS 30'
  fi ;;
 cinematic) shard_graphics='sg.ShadowQuality 3,sg.GlobalIlluminationQuality 3,sg.ReflectionQuality 3,r.DynamicGlobalIlluminationMethod 1,r.ReflectionMethod 1,r.Lumen.DiffuseIndirect.Allow 1,r.Lumen.Reflections.Allow 1,r.ScreenPercentage 100,r.MotionBlurQuality 0,t.MaxFPS 30' ;;
 *) echo 'Choose SHARD_QUALITY=balanced, economy or cinematic.' >&2; exit 2 ;;
esac
