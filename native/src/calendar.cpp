#include "calendar.h"
static const double W[5][4] = {
    {0, .12, .05, 0}, {.05, .3, .8, .1}, {.45, .35, 1, .22}, {1, 1, 1, .75}, {.02, .04, .7, 1}}; // snow wind cloud fog
static const char* NAMES[5] = {"clear", "cloudy", "snow", "blizzard", "fog"};
static constexpr int SEG = 5;
const char* skyName(Sky k) { return k == Sky::None ? "" : NAMES[(int)k]; }
Sky skyFrom(const std::string& s) {
  for (int i = 0; i < 5; i++)
    if (s == NAMES[i]) return (Sky)i;
  return Sky::None;
}
/** four in the first fortnight, each on the heels of a storm; later one in every three days or so */
double thawAt(int seed, double t) {
  double k = 0;
  auto w = [&](double a, double b) { k = std::max(k, smooth(a, a + .18, t) * (1 - smooth(b - .18, b, t))); };
  for (double s : {3.45, 7.05, 10.5, 13.3})
    if (t > s - 1 && t < s + 2) {
      const double a = s + hash3((int)(s * 10), 91, seed) * .25;
      w(a, a + .95 + hash3((int)(s * 10), 92, seed) * .3);
    }
  if (t > 15) {
    const int b = ifloor((t - 15) / 3.1);
    for (int i = std::max(0, b - 1); i <= b + 1; i++) {
      const double a = 15 + i * 3.1 + 1.1 + hash3(i, 93, seed) * .9;
      w(a, a + .85 + hash3(i, 94, seed) * .4);
    }
  }
  return k;
}
Sky kindAt(int seed, int seg) {
  if (seg <= 3) return seg < 2 ? Sky::Clear : Sky::Snow;
  const double d = seg / (double)SEG;
  // storms that always come, in the evening so the approach can be read
  for (double s : {2.7, 6.3, 9.7, 12.5})
    if (ifloor(s * SEG) == seg) return Sky::Blizzard;
  for (double s : {7.7, 14.4, 14.6})
    if (ifloor(s * SEG) == seg) return Sky::Clear;
  // the sky clears after a storm, and it does not snow for ever: weather comes in fronts, with dry days between
  for (double s : {2.7, 6.3, 9.7, 12.5}) {
    if (ifloor(s * SEG) == seg + 1) return Sky::Cloudy;
    if (ifloor(s * SEG) == seg - 1) return Sky::Snow;
    if (ifloor(s * SEG) == seg - 2) return Sky::Clear;
  }
  if (thawAt(seed, (seg + .5) / SEG) > .3) {
    const double r = hash3(seg, 95, seed);
    return r < .42 ? Sky::Cloudy : r < .82 ? Sky::Clear : Sky::Fog;
  }
  constexpr int B = 7;
  const int b = seg / B, at = seg % B;
  if (hash3(b, 78, seed) < .62) {
    const int from = 1 + (int)(hash3(b, 79, seed) * 3), n = 1 + (int)(hash3(b, 80, seed) * 2.3);
    if (at >= from && at < from + n) return d > 4 && n > 1 && at == from && hash3(b, 81, seed) < .34 ? Sky::Blizzard : Sky::Snow;
    if (at == from - 1) return Sky::Cloudy;
  }
  const double r = hash3(seg, 77, seed);
  return r < .2 ? Sky::Cloudy : r < .32 ? Sky::Fog : Sky::Clear;
}
Weather weatherAt(int seed, double t, Sky force) {
  const double s = t * SEG;
  const int i = ifloor(s);
  const double k = smooth(.78, 1, s - i);
  const Sky a = force != Sky::None ? force : kindAt(seed, i), b = force != Sky::None ? force : kindAt(seed, i + 1);
  const double *A = W[(int)a], *B = W[(int)b];
  auto v = [&](int j) { return lrp(A[j], B[j], k); };
  const double gust = noise(t * 220, 0, seed) * .12, night = 1 - smooth(-9, -4, sunAlt(t));
  Weather w;
  w.kind = k > .5 ? b : a;
  w.snow = v(0);
  w.wind = clamp(v(1) + gust * (.4 + v(1)));
  w.cloud = v(2);
  w.fog = v(3);
  w.windDir = noise(t * 1.3, 5, seed) * PI * 1.4;
  w.aurora = clamp((1 - w.cloud * 1.4) * night) * (.35 + .65 * smooth(-.2, .5, noise(t * 5, 9, seed) + (isPolarNight(t) ? .35 : 0)));
  return w;
}
double stormIn(int seed, double t) {
  const int s = ifloor(t * SEG);
  if (kindAt(seed, s) == Sky::Blizzard) return 0;
  for (int i = s + 1; i < s + 6; i++)
    if (kindAt(seed, i) == Sky::Blizzard) return (i / (double)SEG - t) * 24;
  return -1;
}
double airTemp(int seed, double t, const Weather& w, int vardes) {
  const double season = -7 - 21 * (1 - m::cos(2 * PI * (t - .8) / SEASON)) / 2, diurnal = 3.5 * m::cos((hourOf(t) - 14) / 24 * 2 * PI),
               clear = (1 - w.cloud) * (1 - dayLight(t)) * -4;
  const double cold = season + diurnal + clear - w.snow * 3 - (w.kind == Sky::Blizzard ? 4 * w.wind : 0), k = thawAt(seed, t);
  return (k > 0 ? std::max(cold, lrp(cold, 2.5 + diurnal * .5, k)) : cold) + vardes * 1.5;
}
