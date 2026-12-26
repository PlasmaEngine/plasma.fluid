#include <FluidTest/FluidTestPCH.h>

#include <FluidPlugin/Rendering/FluidStatePolicy.h>
#include <TestFramework/Framework/TestFramework.h>

PL_CREATE_SIMPLE_TEST_GROUP(FluidPrecipitation);

PL_CREATE_SIMPLE_TEST(FluidPrecipitation, LocalWeather)
{
  struct Weather
  {
    float GetRainIntensityAt(const plVec3& v) const { return v.x > 0 ? 0.75f : 0.0f; }
    float GetSnowIntensityAt(const plVec3& v) const { return v.y > 0 ? 0.5f : 0.0f; }
  } weather;

  for (plUInt32 mask = 0; mask < 4; ++mask)
  {
    const plVec3 centre((mask & 1) ? 1.0f : -1.0f, (mask & 2) ? 1.0f : -1.0f, 0);
    PL_TEST_FLOAT(plFluidStatePolicy::Precipitation(plFluidMode::Snow, 0.25f, &weather, centre), (mask & 2) ? 0.75f : 0.25f, 0.0f);
    PL_TEST_FLOAT(plFluidStatePolicy::Precipitation(plFluidMode::Water, 0.5f, &weather, centre), (mask & 1) ? 1.0f : 0.5f, 0.0f);
    PL_TEST_FLOAT(plFluidStatePolicy::Precipitation(plFluidMode::Gas, 1.0f, &weather, centre), 0.0f, 0.0f);
    PL_TEST_FLOAT(plFluidStatePolicy::Precipitation<Weather>(plFluidMode::Snow, 0.25f, nullptr, centre), 0.25f, 0.0f);
  }
}

PL_CREATE_SIMPLE_TEST(FluidPrecipitation, SlowSettling)
{
  PL_TEST_BOOL(plFluidStatePolicy::FullPrecision(plFluidMode::Snow));
  PL_TEST_BOOL(plFluidStatePolicy::FullPrecision(plFluidMode::Water));
  PL_TEST_BOOL(!plFluidStatePolicy::FullPrecision(plFluidMode::Gas));
  PL_TEST_INT(plFluidStatePolicy::GridBytesPerTexel(plFluidMode::Snow), 36);
  PL_TEST_INT(plFluidStatePolicy::GridBytesPerTexel(plFluidMode::Water), 52);
  PL_TEST_INT(plFluidStatePolicy::GridBytesPerTexel(plFluidMode::Gas), 32);
  PL_TEST_FLOAT(plFluidStatePolicy::Snowfall(0.1f, 1.0f, 0.0f), 0.0f, 0.0f);

  // One stationary cell, default rate and settle. Read-only material atlas rounding cannot feed back.
  for (plUInt32 hz = 30; hz <= 120; hz *= 2)
  {
    const float dt = 1.0f / hz;
    float packed = 0.0f, loose = 0.0f;
    for (plUInt32 step = 1; step <= 300 * hz; ++step)
    {
      loose += plFluidStatePolicy::Snowfall(0.1f, 1.0f, dt);
      const float settled = loose * (0.5f * dt);
      loose -= settled;
      packed += settled;
      if (packed + loose > 0.4f)
      {
        const float scale = 0.4f / (packed + loose);
        packed *= scale;
        loose *= scale;
      }
      if (step == 60 * hz)
        PL_TEST_FLOAT(packed + loose, 0.1f, 0.0001f);
    }
    PL_TEST_FLOAT(packed + loose, 0.4f, 0.0001f);
  }
}
