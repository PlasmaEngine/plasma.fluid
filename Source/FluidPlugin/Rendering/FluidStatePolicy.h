#pragma once

#include <FluidPlugin/FluidDeclarations.h>

/// A grid has one precipitation scalar. Evaluate weather at its published centre, including weather volumes
/// and shelter, and leave the volume's authored source independent. Gas has no precipitation kernel.
struct plFluidStatePolicy
{
  template <typename Weather>
  static float Precipitation(plUInt8 mode, float fLocal, const Weather* pWeather, const plVec3& vCentre)
  {
    if (mode == plFluidMode::Gas)
      return 0.0f;

    float fWeather = 0.0f;
    if (pWeather != nullptr)
      fWeather = mode == plFluidMode::Snow ? pWeather->GetSnowIntensityAt(vCentre) : pWeather->GetRainIntensityAt(vCentre);

    return plMath::Saturate(fLocal + plMath::Saturate(fWeather));
  }

  // Water substeps and snow settling both add increments smaller than half precision can retain.
  // Only persistent state needs full precision. The read-only material atlas remains compact.
  static constexpr bool FullPrecision(plUInt8 uiMode) { return uiMode == plFluidMode::Water || uiMode == plFluidMode::Snow; }

  static constexpr plUInt32 GridBytesPerTexel(plUInt8 uiMode)
  {
    return 2 * (FullPrecision(uiMode) ? 16u : 8u) + 4u // state pair and obstacle
         + (uiMode == plFluidMode::Gas ? 12u : 0u)    // pressure pair and divergence
         + (uiMode == plFluidMode::Water ? 16u : 0u); // auxiliary pair
  }

  static float Snowfall(float fMetresPerMinute, float fPrecipitation, float fStepTime)
  {
    return fMetresPerMinute * fPrecipitation * fStepTime / 60.0f;
  }
};
