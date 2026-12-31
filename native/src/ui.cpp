/** The interface: windows that open and close, and what is drawn every frame. */
#include "ui_in.h"
Ui::Ui(Kit& k, Game& g) : k(k), c(k.c), g(g), seen(48 * 48) {
  g.ears.push_back([this](const J& m) { hear(m); });
}
// ---------------------------------------------------------------- news from the host
void Ui::hear(const J& m) {
  if (m["m"].str() == "recast" && imId == m["was"].i()) imId = m["id"].i();
  guide.hear(m);
  const Str& t = m["m"].str();
  if (t == "fx" && m["k"].str() == "page") freshPages.push_back({m["k2"].str(), 0});
  else if (t == "toast") toast(m["x"].str(), m["k"].str().c_str());
  else if (t == "got") {
    k.sound("got");
    const Str& i = m["i"].str();
    for (Got& q : gots)
      if (q.i == i) {
        q.n += m["n"].i();
        q.t = 2.6;
        return;
      }
    gots.push_back({i, m["n"].i(), 2.6});
    if (gots.size() > 6) gots.erase(gots.begin());
  } else if (t == "sx") {
    if (cont == "s" + S(m["id"].i()) || (open == "im" && imId == m["id"].i())) close();
  } else if (t == "open") {
    cont = m["id"].str();
    contName = m["name"].str();
    show("pack");
  } else if (t == "trade") {
    tradeLine = m["line"].str();
    tradeWho = m["who"].isNull() ? Str("Áilu") : m["who"].str();
    tradeSet = m["set"].i();
    show("trade");
  } else if (t == "talk") {
    talking = m;
    show("talk");
  } else if (t == "board") show("board");
  else if (t == "forge") {
    forgeId = m["id"].i();
    pickMod.clear();
    show("forge");
  } else if (t == "rite") {
    riteId = m["id"].i();
    sagaTab = "great";
    sagaSel = nextBoss();
    show("saga");
  } else if (t == "boss") heardBoss(m);
  else if (t == "skills") {
  } else if (t == "goal" && guide.teaching()) {
    if (m["id"].str() == "fell") guide.did("fell");
  } else if (t == "goal") {
    k.sound("goal");
    for (const Goal& q : D.goals)
      if (q.id == m["id"].str()) toast("Done: " + q.title, "good");
  } else if (t == "lore") {
    if (onPage) onPage(S(m["n"].i()));
    k.sound("pick");
  } else if (t == "chat") {
    bubbles[m["id"].str()] = {m["x"].str(), 7};
    if (m["id"].str() != g.me) toast(m["name"].str() + ": " + m["x"].str(), "info");
  }
}
void Ui::show(const Str& o) {
  const Str cc = cont, nn = contName;
  if (open != o) {
    close();
    cont = cc;
    contName = nn;
    k.forget(o);
  }
  open = o;
  k.sound(o == "saga" || o == "book" ? "page" : "ui");
  if (o != "build" || !building.empty()) stopBuild();
  if (modify && o != "im") setModify(false);
  sel = {"", -1};
  mapOld = true;
  if (o == "map") explore();
}
void Ui::close() {
  if (open == "forge" && view) view->bench.on = false;
  if (open == "fire" && view) view->hearth.on = false;
  open.clear();
  riteId = 0;
  cont.clear();
  sel = {"", -1};
  hand = {};
  sure.clear();
  if (starts(k.focus, "seek")) k.focus.clear();
  seek.clear();
  seekB.clear();
  ledg.clear();
  trail.clear();
  pop.clear();
  popPin = false;
}
void Ui::frame(double dt, const Aim& t, const Struct* hov, int fps) {
  if (popPin && k.in.hit[0]) {
    putAway();
    k.in.hit[0] = false;
  }
  overSlot = {};
  k.layer = 0;
  const double warm = g.vit(V_WARM, 90);
  c.frost(clamp((34 - warm) / 34) * .95 + (g.w.kind == Sky::Blizzard && !g.st->roofAt(g.x, g.z, g.fy) ? .16 * g.w.wind : 0));
  if (g.sleeping) c.box({0, 0, c.W, c.H}, Col(0x050a14, g.speed > 1 ? .72 : .5));
  names(dt);
  tips(t, hov);
  hud(dt);
  if (typing) {
    const Rect r{16, c.H - 128 - 36, 320, 36};
    k.solid(r);
    if (k.focus != "chat" || k.in.esc) {
      typing = false;
      said.clear();
      k.focus.clear();
    } else if (k.field("chat", r, said, 160, "Say something, Enter to send")) {
      if (!said.empty()) send(J::obj({{"c", "chat"}, {"x", said}}));
      said.clear();
      typing = false;
      k.focus.clear();
    }
  }
  if (open == "pack") pack();
  else if (open == "build") build();
  else if (open == "map") map();
  else if (open == "journal") journal();
  else if (open == "im") change();
  else if (open == "grow") growing();
  else if (open == "trade") trade();
  else if (open == "skills") skills();
  else if (open == "wear") wear();
  else if (open == "board") board();
  else if (open == "talk") talk();
  else if (open == "saga") saga();
  else if (open == "book") book();
  else if (open == "forge") forge();
  else if (open == "fire") fire();
  else if (open == "sauna") sauna();
  if (g.sleeping) sleeper();
  else k.restart("sleeper");
  drops();
  slotCard();
  pageCard(dt);
  crosshair(dt);
  guide.frame(dt);
  origin();
  expT -= dt;
  if (expT < 0) {
    expT = 2;
    explore();
  }
  if (fps > 0)
    c.right(S(fps) + " fps, " + S((int)std::round((view ? view->scale : 1) * 100)) + "%", c.W - 136, 8, 14, Col(snow), BOLD, 19, true);
  for (const J& q : std::exchange(asked, {})) g.send(q);
}
