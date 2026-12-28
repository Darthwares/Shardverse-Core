# Launch-scoped Unreal commands. Keep the server independent of client quality.
case "${SHARD_QUALITY:-balanced}" in
 balanced|economy)
  shard_graphics='sg.ShadowQuality 2,sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.PostProcessQuality 2,sg.EffectsQuality 2,sg.AntiAliasingQuality 2,r.TSR.History.ScreenPercentage 100,r.ScreenPercentage 80,r.MotionBlurQuality 0,r.VolumetricFog.GridPixelSize 16,r.VolumetricFog.GridSizeZ 64,r.Shadow.Virtual.Enable 1,r.Shadow.MaxCSMResolution 1536,r.Shadow.CSM.MaxCascades 3,r.DistanceFieldAO 0,r.AmbientOcclusionLevels 1,r.Lumen.DiffuseIndirect.Allow 0,r.Lumen.Reflections.Allow 0,r.DynamicGlobalIlluminationMethod 0,r.ReflectionMethod 2,r.SSR.Quality 2,r.Nanite 1,t.MaxFPS 45'
  if [[ "${SHARD_QUALITY:-balanced}" == economy ]]; then
    shard_graphics+=',r.ScreenPercentage 66,r.SSR.Quality 0,r.VolumetricFog 0,r.Shadow.Virtual.ResolutionLodBiasDirectional 1,t.MaxFPS 30'
  fi ;;
 cinematic) shard_graphics='sg.ShadowQuality 3,sg.GlobalIlluminationQuality 3,sg.ReflectionQuality 3,r.DynamicGlobalIlluminationMethod 1,r.ReflectionMethod 1,r.Lumen.DiffuseIndirect.Allow 1,r.Lumen.Reflections.Allow 1,r.ScreenPercentage 100,r.MotionBlurQuality 0,t.MaxFPS 30' ;;
 *) echo 'Choose SHARD_QUALITY=balanced, economy or cinematic.' >&2; exit 2 ;;
esac
