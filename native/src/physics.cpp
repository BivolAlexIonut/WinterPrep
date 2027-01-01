#include "physics.h"
#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCapsuleShape.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/SwingTwistConstraint.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>
using namespace JPH;
/** who meets whom: ground meets all that moves; walkers push things; chips only meet the ground */
namespace Lane {
constexpr ObjectLayer Still = 0, Loose = 1, Walker = 2, Limp = 3, Chip = 4;
}
struct BroadOf final : BroadPhaseLayerInterface {
  uint GetNumBroadPhaseLayers() const override { return 2; }
  BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer l) const override { return BroadPhaseLayer(l == Lane::Still ? 0 : 1); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
  const char* GetBroadPhaseLayerName(BroadPhaseLayer) const override { return ""; }
#endif
};
struct WideMeets final : ObjectVsBroadPhaseLayerFilter {
  bool ShouldCollide(ObjectLayer a, BroadPhaseLayer b) const override { return a != Lane::Still || b != BroadPhaseLayer(0); }
};
struct Meets final : ObjectLayerPairFilter {
  bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override {
    if (a > b) std::swap(a, b);
    if (a == Lane::Still) return b == Lane::Loose || b == Lane::Limp || b == Lane::Chip;
    if (b == Lane::Chip || a == Lane::Chip) return false;
    if (a == Lane::Walker) return false;
    return a == Lane::Loose;
  }
};
static Vec3 J3(V3 v) { return Vec3(v.x, v.y, v.z); }
static V3 K3(Vec3Arg v) { return {v.GetX(), v.GetY(), v.GetZ()}; }
static Quat JQ(Qt q) { return Quat(q.x, q.y, q.z, q.w).Normalized(); }
static Qt KQ(QuatArg q) { return {q.GetX(), q.GetY(), q.GetZ(), q.GetW()}; }
static Qt blendQ(Qt a, Qt b, float t) {
  const float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, r = 1 - t;
  Qt o{a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s};
  const float l = std::sqrt(o.x * o.x + o.y * o.y + o.z * o.z + o.w * o.w);
  return {o.x / l, o.y / l, o.z / l, o.w / l};
}
struct State {
  V3 p0, p1;
  Qt q0, q1;
};
struct Physics::Impl {
  BroadOf broad;
  WideMeets wide;
  Meets meets;
  TempAllocatorImplWithMallocFallback temp{4 * 1024 * 1024};
  JobSystemSingleThreaded jobs{cMaxPhysicsJobs};
  PhysicsSystem sys;
  const World* w = nullptr;
  const WorldState* st = nullptr;
  double acc = 0, scan = 0, alpha = 1;
  int next = 1, seenV = -1;
  BodyID land;
  bool hasLand = false;
  double lx = 1e9, lz = 1e9;
  struct Fix {
    BodyID b;
    int stamp;
    uint64_t key;
  };
  std::unordered_map<int, Fix> fixed;
  int stamp = 0;
  struct Loose {
    BodyID b;
    V3 off;
    double s;
    bool asleep = false;
    State st;
    Ref<Constraint> hinge;
    double t = 0;
    double dir = 0;
    bool tree = false;
  };
  std::map<int, Loose> loose;
  struct Joint {
    int node;
    BodyID b;
    Qt back;
    V3 off;
    State st;
  };
  struct Doll {
    std::vector<Joint> j;
    std::vector<Ref<Constraint>> c;
  };
  std::map<int, Doll> dolls;
  struct Walk {
    BodyID b;
    V3 to;
    int stamp;
  };
  std::map<int, Walk> walkers;
  int walkStamp = 0;
  BodyInterface& bi() { return sys.GetBodyInterfaceNoLock(); }
  const BodyInterface& bi() const { return sys.GetBodyInterfaceNoLock(); }
  void kill(BodyID b) {
    if (b.IsInvalid()) return;
    bi().RemoveBody(b);
    bi().DestroyBody(b);
  }
  void clear() {
    for (auto& [i, d] : dolls) {
      for (auto& c : d.c) sys.RemoveConstraint(c);
      for (auto& j : d.j) kill(j.b);
    }
    dolls.clear();
    for (auto& [i, l] : loose) {
      if (l.hinge) sys.RemoveConstraint(l.hinge);
      kill(l.b);
    }
    loose.clear();
    for (auto& [i, f] : fixed) kill(f.b);
    fixed.clear();
    for (auto& [i, q] : walkers) kill(q.b);
    walkers.clear();
    if (hasLand) kill(land);
    hasLand = false;
    lx = lz = 1e9;
    seenV = -1;
    scan = 0;
  }
  void read(State& s, BodyID b, bool jump = false) {
    s.p0 = s.p1;
    s.q0 = s.q1;
    RVec3 p;
    Quat q;
    bi().GetPositionAndRotation(b, p, q);
    s.p1 = K3(Vec3(p));
    s.q1 = KQ(q);
    if (jump) {
      s.p0 = s.p1;
      s.q0 = s.q1;
    }
  }
  BodyID still(const Shape* s, V3 p, Qt q, double fr = .8) {
    BodyCreationSettings c(s, RVec3(J3(p)), JQ(q), EMotionType::Static, Lane::Still);
    c.mFriction = (float)fr;
    c.mRestitution = .05f;
    return bi().CreateAndAddBody(c, EActivation::DontActivate);
  }
  void ground(V3 f) {
    constexpr int N = 96;
    constexpr double E = .6;
    if (std::fabs(f.x - lx) < 9 && std::fabs(f.z - lz) < 9) return;
    lx = std::floor(f.x / E) * E;
    lz = std::floor(f.z / E) * E;
    std::vector<float> h(N * N);
    const double x0 = lx - N / 2 * E, z0 = lz - N / 2 * E;
    for (int j = 0; j < N; j++)
      for (int i = 0; i < N; i++) {
        const double x = clamp(x0 + i * E, -HALF, HALF), z = clamp(z0 + j * E, -HALF, HALF);
        h[j * N + i] = (float)std::max(w->height(x, z), w->isWater(x, z) ? 0. : -9.);
      }
    HeightFieldShapeSettings s(h.data(), Vec3::sZero(), Vec3((float)E, 1, (float)E), N);
    s.mBlockSize = 4;
    const auto r = s.Create();
    if (r.HasError()) return;
    if (hasLand) kill(land);
    land = still(r.Get(), {x0, 0, z0}, {});
    hasLand = true;
    for (auto& [i, l] : loose)
      if (std::fabs(l.st.p1.x - lx) < 26 && std::fabs(l.st.p1.z - lz) < 26 && !l.asleep) bi().ActivateBody(l.b);
  }
  static Ref<Shape> box(double x, double y, double z) {
    x = std::max(x, .02);
    y = std::max(y, .02);
    z = std::max(z, .02);
    return new BoxShape(Vec3((float)x, (float)y, (float)z), (float)std::min({.02, x * .4, y * .4, z * .4}));
  }
  /** trunks, rocks and everything built within reach */
  void around(V3 f) {
    stamp++;
    auto put = [&](int id, uint64_t key, auto make) {
      auto i = fixed.find(id);
      if (i != fixed.end() && i->second.key == key) {
        i->second.stamp = stamp;
        return;
      }
      if (i != fixed.end()) kill(i->second.b);
      const BodyID b = make();
      fixed[id] = {b, stamp, key};
    };
    constexpr double R = 22;
    w->near(f.x, f.z, R, [&](const Node& n) {
      if (!n.d->block || st->gone(n.id)) return;
      put(-n.id - 1, 1, [&] {
        const double r = std::max(.12, n.d->r * n.s), h = n.d->tree ? 5 : r * .9;
        Ref<Shape> s = new CylinderShape((float)(h / 2), (float)r, .02f);
        return still(s, {n.x, n.y + h / 2 - .1, n.z}, {});
      });
    });
    st->structsNear(f.x, f.z, R, [&](const Struct& s) {
      const Kind k = s.d->kind;
      if (k == Kind::Wall || s.t == "roof" || s.t == "page" || s.t == "icehole") return;
      const uint64_t key = (uint64_t)(s.open ? 2 : 1) + (uint64_t)(int64_t)(s.y * 64) * 8;
      put(s.id, key, [&]() -> BodyID {
        const double a = yawOf(s);
        const Qt q = ::axis({0, 1, 0}, a);
        if (k == Kind::Cell) return still(box(1, .1, 1), {s.x, s.y + FLOOR_TOP - .1, s.z}, {});
        if (k == Kind::Edge) {
          const double h = isLow(s.t) ? .5 : 1.2;
          if (isDoor(s.t) || s.t == "wall_arch") {
            StaticCompoundShapeSettings c;
            for (int i : {-1, 1}) c.AddShape(Vec3(.75f * i, 0, 0), Quat::sIdentity(), box(.25, h, .09));
            if (!s.open && s.t != "wall_arch") c.AddShape(Vec3::sZero(), Quat::sIdentity(), box(.5, h, .06));
            return still(c.Create().Get(), {s.x, s.y + h, s.z}, q);
          }
          return still(box(1, h, .1), {s.x, s.y + h, s.z}, q);
        }
        if (k == Kind::Stair) {
          const double L = std::hypot(2., STOREY);
          return still(box(.9, .08, L / 2), {s.x, s.y + STOREY / 2, s.z}, mul(q, ::axis({1, 0, 0}, -std::atan2(STOREY, 2))));
        }
        const int m = A.model(s.t);
        const V3 lo = m < 0 ? V3(-.2, 0, -.2) : A.models[m].lo, hi = m < 0 ? V3(.2, .4, .2) : A.models[m].hi;
        const double bx = s.d->hasBox ? s.d->box[0] : (hi.x - lo.x) / 2, bz = s.d->hasBox ? s.d->box[1] : (hi.z - lo.z) / 2,
                     h = std::max(.04, std::min(1.8, (double)hi.y));
        if (bx < .03 || bz < .03) return still(box((hi.x - lo.x) / 2, .03, (hi.z - lo.z) / 2), {s.x, s.y + .03, s.z}, q);
        return still(box(bx, h / 2, bz), {s.x, s.y + h / 2, s.z}, q);
      });
    });
    for (auto i = fixed.begin(); i != fixed.end();)
      if (i->second.stamp != stamp) {
        const V3 p = K3(Vec3(bi().GetPosition(i->second.b)));
        kill(i->second.b);
        for (auto& [k, l] : loose)
          if (len(l.st.p1 - p) < 4) {
            bi().ActivateBody(l.b);
            l.asleep = false;
          }
        i = fixed.erase(i);
      } else ++i;
  }
  /** the shape of a loose model: a rod when long and round, else a box. `off` is where its middle is */
  Ref<Shape> shapeOf(int m, double s, V3& off) {
    const V3 lo = A.models[m].lo * (float)s, hi = A.models[m].hi * (float)s, e = (hi - lo) * .5f;
    off = (hi + lo) * .5f;
    const float d[3] = {e.x, e.y, e.z};
    int a = 0;
    for (int i = 1; i < 3; i++)
      if (d[i] > d[a]) a = i;
    const float u = d[(a + 1) % 3], v = d[(a + 2) % 3], r = std::max(.018f, std::min(u, v));
    if (d[a] > 2.2f * std::max(u, v) && std::max(u, v) < 2.4f * std::min(u, v)) {
      Ref<Shape> c = new CylinderShape(d[a], std::max(.02f, (u + v) * .5f), std::min(.02f, r * .5f));
      return a == 1 ? c
                    : Ref<Shape>(new RotatedTranslatedShape(
                          Vec3::sZero(), a == 0 ? Quat::sRotation(Vec3::sAxisZ(), JPH_PI / 2) : Quat::sRotation(Vec3::sAxisX(), JPH_PI / 2),
                          c));
    }
    return box(std::max(.03f, e.x * .92f), std::max(.03f, e.y * .94f), std::max(.03f, e.z * .92f));
  }
};
static int users = 0;
Physics::Physics() {
  if (!users++) {
    RegisterDefaultAllocator();
    Factory::sInstance = new Factory();
    RegisterTypes();
  }
  I = std::make_unique<Impl>();
  I->sys.Init(1600, 0, 4096, 2048, I->broad, I->wide, I->meets);
  I->sys.SetGravity(Vec3(0, -9.81f, 0));
  PhysicsSettings s = I->sys.GetPhysicsSettings();
  s.mTimeBeforeSleep = .6f;
  s.mPointVelocitySleepThreshold = .09f;
  I->sys.SetPhysicsSettings(s);
}
Physics::~Physics() {
  I->clear();
  I.reset();
  if (!--users) {
    UnregisterTypes();
    delete Factory::sInstance;
    Factory::sInstance = nullptr;
  }
}
void Physics::enter(const World* w, const WorldState* st) {
  I->clear();
  I->w = w;
  I->st = st;
}
bool Physics::on() const { return I->w; }
void Physics::step(double dt, V3 f) {
  Impl& P = *I;
  if (!P.w || !std::isfinite(f.x + f.z)) return;
  P.ground(f);
  if ((P.scan -= dt) <= 0 || P.seenV != P.st->version) {
    P.scan = .5;
    P.seenV = P.st->version;
    P.around(f);
  }
  constexpr double H = 1 / 60.;
  P.acc = std::min(P.acc + dt, 4 * H);
  bool any = false;
  while (P.acc >= H) {
    P.acc -= H;
    any = true;
    for (auto& [i, q] : P.walkers) P.bi().MoveKinematic(q.b, RVec3(J3(q.to)), Quat::sIdentity(), (float)H);
    P.sys.Update((float)H, 1, &P.temp, &P.jobs);
    for (auto& [i, l] : P.loose) {
      l.t += H;
      l.asleep = !P.bi().IsActive(l.b);
      P.read(l.st, l.b, l.asleep);
      if (l.hinge) {
        const V3 up = K3(P.bi().GetRotation(l.b) * Vec3::sAxisY());
        if (up.y < .32f || l.t > 4) {
          P.sys.RemoveConstraint(l.hinge);
          l.hinge = nullptr;
        }
      }
    }
    for (auto& [i, d] : P.dolls)
      for (auto& j : d.j) P.read(j.st, j.b, !P.bi().IsActive(j.b));
  }
  (void)any;
  P.alpha = P.acc / H;
}
void Physics::walker(int key, V3 p, double r, double h, double) {
  Impl& P = *I;
  if (!P.w) return;
  const V3 c = p + V3(0, h / 2 + .05, 0);
  auto i = P.walkers.find(key);
  if (i == P.walkers.end()) {
    if (P.walkers.size() > 40) return;
    BodyCreationSettings s(new CapsuleShape((float)std::max(.05, h / 2 - r), (float)r), RVec3(J3(c)), Quat::sIdentity(),
                           EMotionType::Kinematic, Lane::Walker);
    s.mFriction = .3f;
    i = P.walkers.insert({key, {P.bi().CreateAndAddBody(s, EActivation::Activate), c, 0}}).first;
  }
  if (len(i->second.to - c) > 3) P.bi().SetPosition(i->second.b, RVec3(J3(c)), EActivation::Activate);
  i->second.to = c;
  i->second.stamp = P.walkStamp;
}
void Physics::walkersDone() {
  Impl& P = *I;
  for (auto i = P.walkers.begin(); i != P.walkers.end();)
    if (i->second.stamp != P.walkStamp) {
      P.kill(i->second.b);
      i = P.walkers.erase(i);
    } else ++i;
  P.walkStamp++;
}
int Physics::drop(int m, V3 p, Qt q, double s, V3 v, V3 spin, double kg, bool asleep, bool chip) {
  Impl& P = *I;
  if (!P.w || m < 0 || P.loose.size() > 420 || !std::isfinite(p.x + p.y + p.z)) return 0;
  Impl::Loose l;
  l.s = s;
  Ref<Shape> sh = P.shapeOf(m, s, l.off);
  const Vec3 c = J3(p) + JQ(q) * J3(l.off);
  BodyCreationSettings b(sh, RVec3(c), JQ(q), EMotionType::Dynamic, chip ? Lane::Chip : Lane::Loose);
  b.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
  b.mMassPropertiesOverride.mMass = (float)clamp(kg, .15, 60);
  b.mFriction = .62f;
  b.mRestitution = .16f;
  b.mLinearDamping = .2f;
  b.mAngularDamping = chip ? .5f : 1.3f;
  b.mMaxLinearVelocity = 30;
  b.mLinearVelocity = J3(v);
  b.mAngularVelocity = J3(spin);
  l.b = P.bi().CreateAndAddBody(b, asleep ? EActivation::DontActivate : EActivation::Activate);
  if (l.b.IsInvalid()) return 0;
  l.asleep = asleep;
  P.read(l.st, l.b, true);
  P.read(l.st, l.b, true);
  const int id = P.next++;
  P.loose[id] = l;
  return id;
}
void Physics::shift(int id, V3 p) {
  auto i = I->loose.find(id);
  if (i == I->loose.end()) return;
  I->bi().SetPosition(i->second.b, RVec3(J3(p)), EActivation::Activate);
  I->read(i->second.st, i->second.b, true);
  I->read(i->second.st, i->second.b, true);
}
double Physics::land(double x, double z) const {
  constexpr double E = .6;
  const World* w = I->w;
  if (!w) return 0;
  auto h = [&](double u, double v) { return std::max(w->height(u, v), w->isWater(u, v) ? 0. : -9.); };
  const double i = std::floor(x / E) * E, j = std::floor(z / E) * E, a = (x - i) / E, b = (z - j) / E;
  return (h(i, j) * (1 - a) + h(i + E, j) * a) * (1 - b) + (h(i, j + E) * (1 - a) + h(i + E, j + E) * a) * b;
}
void Physics::remove(int id) {
  if (auto i = I->loose.find(id); i != I->loose.end()) {
    if (i->second.hinge) I->sys.RemoveConstraint(i->second.hinge);
    I->kill(i->second.b);
    I->loose.erase(i);
  } else if (auto d = I->dolls.find(id); d != I->dolls.end()) {
    for (auto& c : d->second.c) I->sys.RemoveConstraint(c);
    for (auto& j : d->second.j) I->kill(j.b);
    I->dolls.erase(d);
  }
}
bool Physics::get(int id, Thing& t) const {
  auto i = I->loose.find(id);
  if (i == I->loose.end()) return false;
  const auto& l = i->second;
  const float a = (float)I->alpha;
  const V3 p = mix(l.st.p0, l.st.p1, a);
  const Qt q = blendQ(l.st.q0, l.st.q1, a);
  t.at = M4::trs(p, q, V3(1)) * M4::trs(l.off * -1.f, {}, V3(l.s));
  t.moving = !l.asleep;
  return true;
}
bool Physics::resting(int id) const {
  auto i = I->loose.find(id);
  return i == I->loose.end() || i->second.asleep;
}
void Physics::push(V3 at, double r, V3 v) {
  for (auto& [i, l] : I->loose)
    if (!l.tree) {
      const V3 d = l.st.p1 - at;
      const float k = 1 - len(d) / (float)r;
      if (k > 0)
        I->bi().AddLinearAndAngularVelocity(l.b, J3(v * k + norm(d + V3(0, .3, 0)) * (len(v) * k * .5f)),
                                            Vec3((float)(i % 5 - 2), 1, (float)(i % 7 - 3)) * k * 2.f),
            I->bi().ActivateBody(l.b);
    }
}
int Physics::count() const { return (int)(I->loose.size() + I->dolls.size()); }
int Physics::fell(int m, V3 base, double yaw, double s, double dir) {
  Impl& P = *I;
  if (!P.w || m < 0) return 0;
  const double H = A.models[m].hi.y * s, R = std::max(.3, (double)std::min(A.models[m].hi.x, A.models[m].hi.z) * s);
  StaticCompoundShapeSettings c;
  c.AddShape(Vec3(0, (float)(H * .47), 0), Quat::sIdentity(), new CylinderShape((float)(H * .43), (float)(.13 * s), .02f));
  for (int i = 0; i < 4; i++) {
    const double k = .34 + i * .17, r = R * (1 - k) * .62 + .08;
    c.AddShape(Vec3(0, (float)(H * k), 0), Quat::sIdentity(), new SphereShape((float)r));
  }
  const auto sh = c.Create();
  if (sh.HasError()) return 0;
  Impl::Loose l;
  l.s = s;
  l.tree = true;
  l.dir = dir;
  const Qt q = ::axis({0, 1, 0}, yaw);
  const V3 ax(std::cos(dir), 0, -std::sin(dir));
  BodyCreationSettings b(sh.Get(), RVec3(J3(base + V3(0, .16, 0))), JQ(mul(::axis(ax, .05), q)), EMotionType::Dynamic, Lane::Loose);
  b.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
  b.mMassPropertiesOverride.mMass = 260;
  b.mFriction = .7f;
  b.mRestitution = .1f;
  b.mAngularDamping = .02f;
  b.mLinearDamping = .02f;
  Body* B = P.sys.GetBodyInterfaceNoLock().CreateBody(b);
  if (!B) return 0;
  P.bi().AddBody(B->GetID(), EActivation::Activate);
  B->SetAngularVelocity(J3(ax * .62f));
  l.b = B->GetID();
  HingeConstraintSettings h;
  h.mSpace = EConstraintSpace::WorldSpace;
  h.mPoint1 = h.mPoint2 = RVec3(J3(base + V3(0, .16, 0)));
  h.mHingeAxis1 = h.mHingeAxis2 = J3(ax);
  h.mNormalAxis1 = h.mNormalAxis2 = Vec3::sAxisY();
  l.hinge = h.Create(Body::sFixedToWorld, *B);
  P.sys.AddConstraint(l.hinge);
  P.read(l.st, l.b, true);
  P.read(l.st, l.b, true);
  l.off = {};
  const int id = P.next++;
  P.loose[id] = l;
  return id;
}
/** which joints become solid pieces, how thick they are, and how they bend. Thickness is a share of the piece's own length when below zero */
struct Piece {
  const char *a, *b;
  double r;
  const char* up;
  int bend;
  double lo, hi;
};
static const Piece MAN[] = {{"hips", "spine", .15, "", 0, 0, 0},
                            {"chest", "head", .15, "hips", 0, .5, .4},
                            {"head", "", .16, "chest", 0, .6, .7},
                            {"armL", "foreL", .055, "chest", 0, 1.5, .6},
                            {"foreL", "handL", .05, "armL", -1, -2.4, .05},
                            {"armR", "foreR", .055, "chest", 0, 1.5, .6},
                            {"foreR", "handR", .05, "armR", -1, -2.4, .05},
                            {"legL", "shinL", .075, "hips", 0, 1.1, .4},
                            {"shinL", "footL", .065, "legL", 1, -.05, 2.3},
                            {"legR", "shinR", .075, "hips", 0, 1.1, .4},
                            {"shinR", "footR", .065, "legR", 1, -.05, 2.3}};
static const Piece BEAST[] = {
    {"body", "chest", 0, "", 0, 0, 0},        {"chest", "neck", 0, "body", 0, .35, .3}, {"neck", "head", -.42, "chest", 0, .6, .4},
    {"head", "", 0, "neck", 0, .5, .4},       {"fL", "FL", -.24, "chest", 0, .8, .3},   {"FL", "pfL", -.18, "fL", 1, -.1, 1.9},
    {"fR", "FR", -.24, "chest", 0, .8, .3},   {"FR", "pfR", -.18, "fR", 1, -.1, 1.9},   {"bL", "HL", -.26, "body", 0, .8, .3},
    {"HL", "pbL", -.18, "bL", -1, -1.9, .1},  {"bR", "HR", -.26, "body", 0, .8, .3},    {"HR", "pbR", -.18, "bR", -1, -1.9, .1},
    {"tail", "tail2", -.3, "body", 0, .9, .3}};
int Physics::limp(const Actor& a, V3 v, V3 blow) {
  Impl& P = *I;
  if (!P.w || P.dolls.size() > 9) return 0;
  const bool man = a.rig.node("handL") >= 0, beast = !man && a.rig.node("pfL") >= 0;
  const M4 W = a.world();
  const Qt face = yxz(a.pitch, a.yaw, 0);
  const std::vector<Qt>& Q = a.turns();
  auto at = [&](int n) { return W.at({a.node[n].m[12], a.node[n].m[13], a.node[n].m[14]}); };
  Impl::Doll d;
  std::map<Str, std::pair<Body*, int>> made;
  Ref<GroupFilterTable> none = new GroupFilterTable(1);
  const CollisionGroup group(none, (CollisionGroup::GroupID)P.next, 0);
  std::vector<Piece> l;
  if (man) l.assign(std::begin(MAN), std::end(MAN));
  else if (beast) l.assign(std::begin(BEAST), std::end(BEAST));
  else l.push_back({a.rig.node("body") >= 0 ? "body" : "root", "", 0, "", 0, 0, 0});
  double big = .2;
  {
    V3 lo(1e9), hi(-1e9);
    for (size_t i = 0; i < a.node.size(); i++) {
      const V3 p = at((int)i);
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
      hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    big = std::max(.12, (double)len(hi - lo));
  }
  const double stance = beast ? std::max(.05, (double)std::fabs(a.rig.nodes[a.rig.node("fL")].t.x)) : .2, K = a.scale;
  const double mass = man ? 75 : clamp(big * big * big * 26, 3., 420.);
  for (const Piece& p : l) {
    int n = a.rig.node(p.a);
    if (man && n < 0 && Str(p.a) == "chest") n = a.rig.node("spine");
    const int e = *p.b ? a.rig.node(p.b) : -1;
    if (n < 0) continue;
    const V3 o = at(n);
    V3 to = e >= 0 ? at(e) : o;
    const Qt g = mul(face, Q[n]);
    double r = p.r > 0 ? p.r * K * (man && big > 2.6 ? 1.9 : 1) : 0;
    const V3 up = K3(JQ(g) * Vec3::sAxisY()), fw = K3(JQ(g) * Vec3::sAxisZ());
    if (!man && !p.r) {
      r = beast ? stance * K * 1.25 : big * .22;
      if (!strcmp(p.a, "head")) {
        r = std::max(.03, (double)len(at(a.rig.node("neck")) - o) * .42);
        to = o + fw * (float)(r * 1.6);
      } else if (!beast) to = o + fw * (float)(big * .25);
    }
    if (e < 0 && man) to = o + up * (float)(r * .9);
    const double L = len(to - o);
    if (p.r < 0) r = std::max(.012, -p.r * L);
    const V3 mid = (o + to) * .5f;
    const V3 dir = L > 1e-3 ? norm(to - o) : up;
    const Quat al = Quat::sFromTo(Vec3::sAxisY(), J3(dir));
    Ref<Shape> s = L > .02 ? Ref<Shape>(new CapsuleShape((float)std::max(.01, L / 2), (float)r)) : Ref<Shape>(new SphereShape((float)r));
    BodyCreationSettings c(s, RVec3(J3(mid)), al, EMotionType::Dynamic, Lane::Limp);
    c.mCollisionGroup = group;
    c.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
    const double vol = r * r * (L + r);
    c.mMassPropertiesOverride.mMass = (float)clamp(vol * (man ? 900 : 900) * (big > 2.6 ? .6 : 1), mass * .015, mass * .5);
    c.mFriction = .75f;
    c.mRestitution = .05f;
    c.mLinearDamping = .15f;
    c.mAngularDamping = 1.1f;
    c.mMaxAngularVelocity = 16;
    c.mMaxLinearVelocity = 18;
    const bool core = !strcmp(p.a, "chest") || !strcmp(p.a, "body") || !strcmp(p.a, "head") || !strcmp(p.a, "hips");
    c.mLinearVelocity = J3(v + blow * (core ? 1.f : .35f));
    Body* B = P.bi().CreateBody(c);
    if (!B) break;
    P.bi().AddBody(B->GetID(), EActivation::Activate);
    const Quat inv = al.Conjugated();
    d.j.push_back({n, B->GetID(), KQ(inv * JQ(g)), K3(inv * J3(o - mid)), {}});
    made[p.a] = {B, n};
    if (!*p.up) continue;
    auto u = made.find(p.up);
    if (u == made.end()) continue;
    Body* U = u->second.first;
    const Quat gu = JQ(mul(face, Q[u->second.second]));
    if (p.bend) {
      HingeConstraintSettings h;
      h.mSpace = EConstraintSpace::WorldSpace;
      h.mPoint1 = h.mPoint2 = RVec3(J3(o));
      h.mHingeAxis1 = h.mHingeAxis2 = gu * Vec3::sAxisX();
      h.mNormalAxis1 = h.mNormalAxis2 = gu * Vec3::sAxisY();
      const Quat rel = gu.Conjugated() * JQ(g);
      const double now = 2 * std::atan2(rel.GetX(), rel.GetW());
      h.mLimitsMin = (float)clamp(p.lo - wrapPi(now), -3., 0.);
      h.mLimitsMax = (float)clamp(p.hi - wrapPi(now), 0., 3.);
      h.mMaxFrictionTorque = (float)(mass * .02);
      d.c.push_back(h.Create(*U, *B));
    } else {
      SwingTwistConstraintSettings h;
      h.mSpace = EConstraintSpace::WorldSpace;
      h.mPosition1 = h.mPosition2 = RVec3(J3(o));
      h.mTwistAxis1 = h.mTwistAxis2 = J3(dir);
      h.mPlaneAxis1 = h.mPlaneAxis2 = J3(norm(cross(dir, std::fabs(dir.y) < .8f ? V3(0, 1, 0) : V3(1, 0, 0))));
      h.mNormalHalfConeAngle = h.mPlaneHalfConeAngle = (float)p.lo;
      h.mTwistMinAngle = (float)-p.hi;
      h.mTwistMaxAngle = (float)p.hi;
      h.mMaxFrictionTorque = (float)(mass * .03);
      d.c.push_back(h.Create(*U, *B));
    }
    P.sys.AddConstraint(d.c.back());
  }
  if (d.j.empty()) return 0;
  for (auto& j : d.j) {
    P.read(j.st, j.b, true);
    P.read(j.st, j.b, true);
  }
  const int id = P.next++;
  P.dolls[id] = std::move(d);
  return id;
}
void Physics::pose(int id, Actor& a) const {
  auto i = I->dolls.find(id);
  if (i == I->dolls.end()) return;
  std::vector<std::pair<int, M4>> l;
  const float k = (float)I->alpha;
  for (const auto& j : i->second.j) {
    const V3 p = mix(j.st.p0, j.st.p1, k);
    const Qt q = blendQ(j.st.q0, j.st.q1, k);
    l.push_back({j.node, M4::trs(p, q, V3(1)) * M4::trs(j.off, j.back, V3(1))});
  }
  a.rag(l);
}
V3 Physics::middle(int id) const {
  auto i = I->dolls.find(id);
  return i == I->dolls.end() || i->second.j.empty() ? V3() : i->second.j[0].st.p1;
}
