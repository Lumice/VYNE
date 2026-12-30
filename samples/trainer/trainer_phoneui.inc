{
    const bool native = pa::nativeTiles.load() == 1;
    static int tabR = 0, tabA = 0;
    static std::string fid;
    static std::string toast;
    static unsigned long long toastUntil = 0;
    struct Wd { std::string id; float x, y, w, h; int kind; std::string feat; int tab; std::function<void(Ctx&, int)> act; };
    static std::vector<Wd> wds;
    static const auto say = [](const std::string& m) { toast = m, toastUntil = GetTickCount64() + 2500; };

    if (const int l = pa::launch.exchange(0); l == 1 || l == 2) { screen = l, focus = -1, fid.clear(), wds.clear(), changed = true; Log(l == 1 ? "phoneui: Radar+ opened" : "phoneui: AUTOVY opened"); }
    if (pa::exitReq.exchange(0)) { if (screen) Log("phoneui: the phone sent EXIT: app closed"); screen = 0, focus = -1, changed = true; }
    enum : unsigned short { kLB = 0x0100, kRB = 0x0200 };
    unsigned short kb = 0;
    const bool homeTile = screen == 0 && native && pa::focusedTile.load() > 0;
    if ((screen > 0 || homeTile) && phoneOut) {
        DWORD fpid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &fpid);
        if (fpid == GetCurrentProcessId() && !trainer::mny::typing.load()) {
            const auto K = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
            if (K(VK_UP) || K('W')) kb |= kUp;
            if (K(VK_DOWN) || K('S')) kb |= kDown;
            if (K(VK_LEFT) || K('A')) kb |= kLeft;
            if (K(VK_RIGHT) || K('D')) kb |= kRight;
            if (K(VK_RETURN) || K(VK_SPACE)) kb |= kA;
            if (K(VK_BACK) || K(VK_ESCAPE)) kb |= kB;
            if (K('Q')) kb |= kLB;
            if (K('E')) kb |= kRB;
        }
    }
    if ((screen > 0 || homeTile) && phoneOut) {
        static const std::uint32_t cUp = HashName32("INPUT_CELLPHONE_UP"), cDown = HashName32("INPUT_CELLPHONE_DOWN"),
                                   cLeft = HashName32("INPUT_CELLPHONE_LEFT"), cRight = HashName32("INPUT_CELLPHONE_RIGHT"),
                                   cSel = HashName32("INPUT_CELLPHONE_SELECT"), cCan = HashName32("INPUT_CELLPHONE_CANCEL"),
                                   cLb = HashName32("INPUT_CELLPHONE_SCROLL_BACKWARD"), cRb = HashName32("INPUT_CELLPHONE_SCROLL_FORWARD");
        const auto C = [](std::uint32_t h) { return A::IS_CONTROL_PRESSED(0, h); };
        if (screen > 0) {
            if (C(cUp)) kb |= kUp;
            if (C(cDown)) kb |= kDown;
            if (C(cLeft)) kb |= kLeft;
            if (C(cRight)) kb |= kRight;
            if (C(cCan)) kb |= kB;
            if (C(cLb)) kb |= kLB;
            if (C(cRb)) kb |= kRB;
        }
        if (C(cSel)) kb |= kA;
    }
    static unsigned short lastKb = 0;
    const unsigned short padB = b;
    const unsigned short all = static_cast<unsigned short>(b | kb), lastAll = static_cast<unsigned short>(last | lastKb);
    const auto hit = [&](unsigned short m) { return (all & m) && !(lastAll & m); };
    static unsigned long long diagAt = 0;
    if (screen > 0 && phoneOut && now >= diagAt) {
        diagAt = now + 3000;
        char db[220];
        std::snprintf(db, sizeof(db), "phoneui: app %d tab %d, pad %s buttons %04X, keys %04X, %d buttons on screen, highlighted '%s'", screen,
                      screen == 1 ? tabR : tabA, have ? "found" : "NOT FOUND", padB, kb, static_cast<int>(wds.size()), fid.c_str());
        Log(db);
    }

    if (!phoneOut) {
        pa::focusedTile = 0;
        if (screen || focus >= 0) changed = true;
        screen = 0, focus = -1;
    } else if (screen == 0) {
        if (homeTile && hit(kA)) {
            screen = pa::focusedTile.load(), focus = -1, fid.clear(), wds.clear(), changed = true;
            Log(screen == 1 ? "phoneui: Radar+ opened (select on its tile)" : "phoneui: AUTOVY opened (select on its tile)");
        }
        if (!native) {
            if (focus < 0) { if (pressed(kR3)) focus = 0, changed = true; }
            else {
                if (pressed(kLeft) || pressed(kRight)) focus ^= 1, changed = true;
                if (pressed(kA)) screen = focus + 1, fid.clear(), changed = true;
                else if (pressed(kB) || pressed(kR3)) focus = -1, changed = true;
            }
        }
    } else {
        int& tab = screen == 1 ? tabR : tabA;
        const int tabs = screen == 1 ? 3 : 4;
        if (hit(kLB)) tab = (tab + tabs - 1) % tabs, fid.clear(), changed = true;
        if (hit(kRB)) tab = (tab + 1) % tabs, fid.clear(), changed = true;
        if (hit(kB)) screen = 0, changed = true;
        const Wd* cur = nullptr;
        for (const Wd& w : wds) if (w.id == fid) cur = &w;
        if (!cur && !wds.empty()) {
            for (const Wd& w : wds) if (w.kind != 3 && w.kind != 4) { cur = &w; break; }
            if (!cur) cur = &wds[0];
            fid = cur->id;
        }
        const int dir = (all & kUp) ? 1 : (all & kDown) ? 2 : (all & kLeft) ? 3 : (all & kRight) ? 4 : 0;
        bool step = false;
        if (dir != heldDir) { heldDir = dir; if (dir) step = true, nextRep = now + 380; }
        else if (dir && now >= nextRep) step = true, nextRep = now + 140;
        if (step && cur) {
            if (cur->kind == 2 && (dir == 3 || dir == 4)) { if (cur->act) cur->act(c, dir == 4 ? 1 : -1); }
            else {
                const float cx = cur->x + cur->w / 2, cy = cur->y + cur->h / 2;
                const Wd* best = nullptr;
                float bs = 1e9f;
                for (const Wd& w : wds) {
                    if (&w == cur) continue;
                    const float wx = w.x + w.w / 2, wy = w.y + w.h / 2, dx = wx - cx, dy = wy - cy;
                    float along = 0, across = 0;
                    if (dir == 1) along = -dy, across = std::fabs(dx);
                    if (dir == 2) along = dy, across = std::fabs(dx);
                    if (dir == 3) along = -dx, across = std::fabs(dy);
                    if (dir == 4) along = dx, across = std::fabs(dy);
                    if (along < 8.0f) continue;
                    const float sc = along + across * 2.2f;
                    if (sc < bs) bs = sc, best = &w;
                }
                if (best) fid = best->id;
            }
            changed = true;
        }
        if (hit(kA) && cur && cur->act) { Log(("phoneui: pressed '" + cur->id + "'").c_str()); const auto act = cur->act; act(c, 0); changed = true; }
    }
    if (have) last = b;
    lastKb = kb;
    pa::appOpen = phoneOut && screen > 0 ? 1 : 0;
    if (phoneOut && (screen > 0 || focus >= 0)) {
        static const std::uint32_t kEat[] = {HashName32("INPUT_PHONE")};
        for (std::uint32_t k : kEat) A::DISABLE_CONTROL_ACTION(0, k, true);
    }

    struct Dot { float rx, ry, dist; int kind; int hp; float head; std::string name; Ref r{}; };
    static std::vector<Dot> dots;
    static unsigned long long scanAt = 0, telAt = 0;
    static float sessTop = 0, dist = 0, t0100 = 0, best0100 = 0, lastSpd = 0;
    static unsigned long long runStart = 0;
    const Feature* rangeF = Find("leo9.esprange");
    const float range = rangeF ? static_cast<float>(std::max(10, rangeF->i)) : 60.0f;
    if (phoneOut && screen == 1 && now >= scanAt) {
        scanAt = now + 250;
        dots.clear();
        const Vec3 me = A::GET_ENTITY_COORDS(c.ped, true);
        const Vec3 fw = A::GET_ENTITY_FORWARD_VECTOR(c.ped);
        const auto add = [&](const Ref& r, bool veh) {
            if (!Valid(r) || Same(r, c.ped) || (c.inVehicle && Same(r, c.veh))) return;
            const Vec3 p = A::GET_ENTITY_COORDS(r, true);
            const float dx = p.x - me.x, dy = p.y - me.y;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d > range) return;
            Dot o{dx * fw.y - dy * fw.x, dx * fw.x + dy * fw.y, d, 0, 100, A::GET_ENTITY_HEADING(r), {}, r};
            if (veh) {
                o.kind = 4;
                const pa::CarInfo* ci = pa::Car(A::GET_ENTITY_MODEL(r));
                o.name = ci ? ci->name : "Vehicle";
                o.hp = static_cast<int>(std::clamp(A::GET_VEHICLE_BODY_HEALTH(r) / 10.0f, 0.0f, 100.0f));
            } else {
                const char* nm = PedName(ModelOf(r));
                const std::string n = nm ? nm : "";
                const int hp = A::GET_ENTITY_HEALTH(r), mx = std::max(101, A::GET_ENTITY_MAX_HEALTH(r, false));
                o.hp = std::clamp((hp - 100) * 100 / (mx - 100), 0, 100);
                if (A::IS_ENTITY_DEAD(r)) o.kind = 5, o.hp = 0;
                else if (A::IS_PED_A_PLAYER(r)) o.kind = 3;
                else if (A::IS_PED_IN_COMBAT(r, c.ped)) o.kind = 2;
                else if (n.find("cop") != std::string::npos || n.find("sheriff") != std::string::npos || n.find("police") != std::string::npos ||
                         n.find("swat") != std::string::npos || n.find("trooper") != std::string::npos) o.kind = 1;
                o.name = o.kind == 3 ? "Player" : o.kind == 1 ? "Police" : o.kind == 2 ? "Hostile" : o.kind == 5 ? "Dead" : "Civilian";
            }
            dots.push_back(std::move(o));
        };
        for (const Ref& r : Nearby(c, SHVI_ENTITY_PED, range, false)) add(r, false);
        for (const Ref& r : Nearby(c, SHVI_ENTITY_VEHICLE, range, false)) add(r, true);
        std::sort(dots.begin(), dots.end(), [](const Dot& x, const Dot& y) { return x.dist < y.dist; });
    }
    Ref car = c.inVehicle ? c.veh : Ref{};
    if (!Valid(car)) { const Ref lv = A::GET_PLAYERS_LAST_VEHICLE(); if (Valid(lv) && A::DOES_ENTITY_EXIST(lv)) car = lv; }
    const bool haveCar = Valid(car);
    const float kmh = haveCar ? A::GET_ENTITY_SPEED(car) * 3.6f : 0.0f;
    if (c.inVehicle && now >= telAt) {
        const float dt = telAt ? (now - telAt + 100) / 1000.0f : 0.0f;
        telAt = now + 100;
        if (!Same(c.veh, topVeh)) topVeh = c.veh, sessTop = 0, dist = 0, best0100 = 0, runStart = 0;
        sessTop = std::max(sessTop, kmh);
        dist += kmh / 3.6f * std::min(dt, 0.5f);
        if (kmh < 2.0f) runStart = now;
        else if (runStart && lastSpd < 100.0f && kmh >= 100.0f) {
            t0100 = (now - runStart) / 1000.0f;
            if (!best0100 || t0100 < best0100) best0100 = t0100;
            runStart = 0;
        }
        lastSpd = kmh;
    }

    if (!changed && now < nextView) return;
    nextView = now + 120;
    pa::View v;
    v.enabled = true, v.screen = screen, v.focus = native && screen == 0 ? -2 : focus;
    pa::Scene S;
    std::vector<Wd> W;
    const float H = 1000.0f * std::clamp(pa::aspect.load(), 1.2f, 2.6f);
    constexpr unsigned kBg = 0x0C0914, kPanel = 0x15111F, kPanel2 = 0x1D1730, kLine = 0x2C2445, kAcc = 0x8B3DFF, kAcc2 = 0xB58CFF,
                       kTxt = 0xFFFFFF, kSub = 0xA79DC2, kGreen = 0x3CE08C, kRed = 0xFF4D5E, kBlue = 0x4DA3FF, kYellow = 0xFFC94D;
    const auto R = [&](float x, float y, float w, float h, unsigned col, float a = 1.0f, float rad = 0.0f) { S.p.push_back({0, x, y, w, h, rad, 0, col, a}); };
    const auto Disc = [&](float x, float y, float r, unsigned col, float a = 1.0f) { S.p.push_back({1, x, y, r, 0, 0, 0, col, a}); };
    const auto Ring = [&](float x, float y, float r, float t, unsigned col, float a = 1.0f) { S.p.push_back({2, x, y, r, t, 0, 0, col, a}); };
    const auto Ln = [&](float x1, float y1, float x2, float y2, float t, unsigned col, float a = 1.0f) { S.p.push_back({3, x1, y1, x2, y2, t, 0, col, a}); };
    const auto Arc = [&](float x, float y, float r, float a0, float a1, float t, unsigned col) { S.p.push_back({4, x, y, r, a0, a1, t, col, 1.0f}); };
    const auto Tri = [&](float x1, float y1, float x2, float y2, float x3, float y3, unsigned col, float a = 1.0f) { S.p.push_back({5, x1, y1, x2, y2, x3, y3, col, a}); };
    const auto Box = [&](float x, float y, float w, float h, float rad, float t, unsigned col) { S.p.push_back({6, x, y, w, h, rad, t, col, 1.0f}); };
    const auto T = [&](float x, float y, float w, float size, unsigned col, const std::string& s, int align = 0, bool bold = false) {
        S.t.push_back({x, y, w, size, col, static_cast<unsigned char>(align), bold, s});
    };
    const auto Pct = [](float v) { return std::to_string(static_cast<int>(std::clamp(v, 0.0f, 100.0f) + 0.5f)) + "%"; };
    const auto Widget = [&](const std::string& id, float x, float y, float w, float h, int kind, std::function<void(Ctx&, int)> act) {
        W.push_back({id, x, y, w, h, kind, {}, 0, std::move(act)});
        if (id == fid) Box(x - 4, y - 4, w + 8, h + 8, 14, 4, kAcc2);
    };
    const auto RunFeat = [this](const char* id) {
        Feature* x = Find(id);
        if (!x) return;
        if (x->kind == Kind::Toggle) Set(x->id, !x->on);
        else Activate(*x);
    };
    const auto Toggle = [&](const std::string& id, const char* feat, const std::string& label, float x, float y, float w, float h) {
        const Feature* fe = Find(feat);
        const bool on = fe && fe->on;
        R(x, y, w, h, kPanel, 1, 16);
        T(x + 22, y + h / 2 - 20, w - 140, 27, fe ? kTxt : kSub, label);
        const float tw = 84, th = 42, tx = x + w - tw - 20, ty = y + (h - th) / 2;
        R(tx, ty, tw, th, on ? kAcc : 0x3A3352, 1, th / 2);
        Disc(on ? tx + tw - th / 2 : tx + th / 2, ty + th / 2, th / 2 - 6, kTxt);
        Widget(id, x, y, w, h, 1, [this, feat, label](Ctx&, int) {
            Feature* f2 = Find(feat);
            if (!f2) { say(label + ": NOT IN THIS BUILD"); return; }
            Set(f2->id, !f2->on);
        });
    };
    const auto Slider = [&](const std::string& id, const char* feat, const std::string& label, float x, float y, float w, const char* unit, float mul) {
        Feature* fe = Find(feat);
        double val = 0, lo = 0, hi = 1;
        if (fe && fe->kind == Kind::Int) val = fe->i, lo = fe->imin, hi = fe->imax;
        if (fe && fe->kind == Kind::Float) val = fe->f, lo = fe->fmin, hi = fe->fmax;
        const float t = hi > lo ? static_cast<float>((val - lo) / (hi - lo)) : 0.0f;
        T(x, y, 360, 28, kTxt, label);
        char vb[32];
        std::snprintf(vb, sizeof(vb), mul == 1.0f ? "%.0f %s" : "%.1f%s", val * mul, unit);
        T(x + w - 260, y, 260, 28, kAcc2, fe ? vb : "-", 2);
        const float ty = y + 62;
        R(x, ty - 6, w, 12, 0x3A3352, 1, 6);
        R(x, ty - 6, std::max(12.0f, w * t), 12, kAcc, 1, 6);
        Disc(x + w * t, ty, 19, kTxt);
        Widget(id, x - 10, y - 8, w + 20, 100, 2, [this, feat](Ctx&, int d) {
            Feature* f2 = Find(feat);
            if (!f2 || !d) return;
            if (f2->kind == Kind::Int) f2->i = std::clamp(f2->i + d * f2->istep, f2->imin, f2->imax);
            else if (f2->kind == Kind::Float) f2->f = std::clamp(f2->f + d * f2->fstep, f2->fmin, f2->fmax);
            Activate(*f2);
        });
    };
    const auto Cycle = [&](const std::string& id, const char* feat, const std::string& label, float x, float y, float w, float h) {
        const Feature* fe = Find(feat);
        R(x, y, w, h, kPanel, 1, 16);
        T(x + 22, y + h / 2 - 20, w * 0.45f, 27, fe ? kTxt : kSub, label);
        const std::string v = fe && fe->i >= 0 && fe->i < static_cast<int>(fe->options.size()) ? fe->options[static_cast<std::size_t>(fe->i)] : "-";
        T(x + w * 0.45f, y + h / 2 - 20, w * 0.55f - 22, 27, kAcc2, "< " + v + " >", 2);
        Widget(id, x, y, w, h, 2, [this, feat](Ctx&, int d) {
            Feature* f2 = Find(feat);
            if (!f2 || f2->options.empty()) return;
            const int n = static_cast<int>(f2->options.size());
            f2->i = ((f2->i + (d ? d : 1)) % n + n) % n;
            Activate(*f2);
        });
    };
    const auto Button = [&](const std::string& id, const std::string& label, float x, float y, float w, float h, std::function<void(Ctx&, int)> act, unsigned col = 0x1D1730) {
        R(x, y, w, h, col, 1, 14);
        Box(x, y, w, h, 14, 2, kLine);
        T(x, y + h / 2 - 19, w, 27, kTxt, label, 1);
        Widget(id, x, y, w, h, 0, std::move(act));
    };
    const auto Header = [&](const std::string& title, const std::string& sub, bool radarIcon, float y0) {
        if (radarIcon) {
            Ring(95, y0 + 75, 58, 5, kAcc), Ring(95, y0 + 75, 36, 4, kAcc), Disc(95, y0 + 75, 9, kAcc2);
            Ln(95, y0 + 10, 95, y0 + 140, 3, kAcc), Ln(30, y0 + 75, 160, y0 + 75, 3, kAcc);
        } else {
            R(35, y0 + 75, 125, 38, kAcc, 1, 14);
            Tri(62, y0 + 77, 82, y0 + 45, 125, y0 + 45, kAcc), Tri(62, y0 + 77, 125, y0 + 45, 140, y0 + 77, kAcc);
            Disc(65, y0 + 113, 13, kBg), Disc(130, y0 + 113, 13, kBg);
        }
        T(190, y0 + 18, 600, 66, kTxt, title, 0, true);
        T(192, y0 + 98, 640, 28, kSub, sub);
        Button("close", "X", 870, y0 + 32, 96, 96, [](Ctx&, int) { screen = 0; }, kPanel2);
    };
    const auto Tabs = [&](const std::vector<std::string>& names, int& tab, float y) {
        const float gap = 12, w = (940 - gap * (names.size() - 1)) / names.size();
        for (std::size_t i = 0; i < names.size(); ++i) {
            const float x = 30 + i * (w + gap);
            const bool on = static_cast<int>(i) == tab;
            R(x, y, w, 88, on ? kAcc : kPanel, 1, 16);
            if (!on) Box(x, y, w, 88, 16, 2, kLine);
            T(x, y + 24, w, 29, on ? kTxt : kSub, names[i], 1, on);
            Widget("tab" + std::to_string(i), x, y, w, 88, 3, [&tab, i](Ctx&, int) { tab = static_cast<int>(i); fid.clear(); });
        }
    };
    const auto Gauge = [&](float cx, float cy, float r, float frac, const std::string& big, const std::string& unit, const std::string& name, unsigned col) {
        constexpr float a0 = -2.35f, a1 = 2.35f;
        Arc(cx, cy, r, a0, a1, 12, 0x2E2745);
        if (frac > 0.005f) Arc(cx, cy, r, a0, a0 + (a1 - a0) * std::clamp(frac, 0.0f, 1.0f), 12, col);
        T(cx - r, cy - 34, r * 2, 40, kTxt, big, 1, true);
        T(cx - r, cy + 14, r * 2, 20, kSub, unit, 1);
        T(cx - r - 20, cy + r + 4, r * 2 + 40, 25, kTxt, name, 1);
    };
    const auto Foot = [&](const std::string& left, const std::string& right, unsigned dot) {
        R(0, H - 92, 1000, 92, kBg);
        Ln(30, H - 92, 970, H - 92, 2, kLine);
        T(40, H - 66, 560, 24, kAcc2, left);
        Disc(770, H - 50, 8, dot);
        T(785, H - 66, 190, 24, kTxt, right);
        if (now < toastUntil) {
            R(60, H - 190, 880, 80, kAcc, 0.95f, 18);
            T(60, H - 168, 880, 27, kTxt, toast, 1, true);
        }
    };

    if (screen > 0) {
        R(0, 0, 1000, H, kBg);
        const float y0 = H * 0.065f;
        if (screen == 1) {
            Header("Radar+", "Advanced Entity Tracking", true, y0);
            Tabs({"Radar", "Scanner", "Tracking"}, tabR, y0 + 165);
            const float top0 = y0 + 280;
            int nNpc = 0, nVeh = 0, nPol = 0, nHos = 0;
            for (const Dot& d : dots) (d.kind == 4 ? nVeh : d.kind == 1 ? nPol : d.kind == 2 ? nHos : d.kind == 5 ? nNpc : nNpc)++;
            const auto colOf = [&](int k) { return k == 4 ? kBlue : k == 1 ? kGreen : k == 2 ? kRed : k == 3 ? kYellow : k == 5 ? 0x6B6480u : kAcc2; };
            if (tabR == 0) {
                const float rs = 560, rx = 30, ry = top0, cx = rx + rs / 2, cy = ry + rs / 2, rr = rs / 2 - 26;
                R(rx, ry, rs, rs, kPanel, 1, 18);
                Disc(cx, cy, rr, 0x120E1E);
                Ring(cx, cy, rr, 4, kAcc), Ring(cx, cy, rr * 0.66f, 2, kLine), Ring(cx, cy, rr * 0.33f, 2, kLine);
                Ln(cx - rr, cy, cx + rr, cy, 2, kLine), Ln(cx, cy - rr, cx, cy + rr, 2, kLine);
                Disc(cx, ry + 24, 22, kBg), T(cx - 22, ry + 6, 44, 26, kTxt, "F", 1, true);
                for (const Dot& d : dots) {
                    const float px = cx + d.rx / range * rr, py = cy - d.ry / range * rr;
                    if (d.kind == 4) R(px - 11, py - 7, 22, 14, kBlue, 1, 4);
                    else Disc(px, py, d.kind == 3 ? 10 : 8, colOf(d.kind));
                }
                Tri(cx, cy - 22, cx - 15, cy + 16, cx + 15, cy + 16, kTxt);
                char rb[32];
                std::snprintf(rb, sizeof(rb), "%.0f m", range);
                R(rx + 16, ry + rs - 58, 140, 42, kBg, 0.85f, 12), T(rx + 16, ry + rs - 52, 140, 25, kTxt, rb, 1);
                const float px = 610, pw = 360;
                R(px, ry, pw, rs, kPanel, 1, 18);
                T(px + 22, ry + 18, pw - 40, 27, kTxt, "Selected Target", 0, true);
                static int pick = 0;
                std::vector<const Dot*> people;
                for (const Dot& d : dots) if (d.kind != 4 && d.kind != 5) people.push_back(&d);
                if (pick >= static_cast<int>(people.size())) pick = 0;
                const Dot* tg = people.empty() ? nullptr : people[static_cast<std::size_t>(pick)];
                const Ref tgRef = tg ? tg->r : Ref{};
                const bool tgLocked = tg && Valid(olLock_) && Same(olLock_, tgRef);
                if (tg) {
                    Disc(px + 50, ry + 92, 22, colOf(tg->kind));
                    T(px + 90, ry + 74, pw - 100, 30, colOf(tg->kind), tg->name, 0, true);
                    static const char* kDir[] = {"North", "North-west", "West", "South-west", "South", "South-east", "East", "North-east"};
                    const int di = static_cast<int>(std::fmod(tg->head + 22.5f + 360.0f, 360.0f) / 45.0f) % 8;
                    T(px + 22, ry + 140, pw - 40, 25, kSub, "Distance: " + std::to_string(static_cast<int>(tg->dist)) + " m");
                    T(px + 22, ry + 180, pw - 40, 25, kSub, "Health: " + std::to_string(tg->hp) + "%");
                    T(px + 22, ry + 220, pw - 40, 25, tgLocked ? kAcc2 : kSub, tgLocked ? "OUTLINED (locked)" : std::string("Facing: ") + kDir[di]);
                } else T(px + 22, ry + 80, pw - 40, 25, kSub, "Nobody in range");
                Ln(px + 20, ry + 270, px + pw - 20, ry + 270, 2, kLine);
                T(px + 22, ry + 286, pw - 40, 27, kTxt, "Nearby", 0, true);
                const struct { const char* n; int v; unsigned col; } rows[] = {{"NPC", nNpc, kAcc2}, {"Vehicles", nVeh, kBlue}, {"Police", nPol, kGreen}, {"Hostile", nHos, kRed}};
                for (int i = 0; i < 4; ++i) {
                    const float yy = ry + 340 + i * 52;
                    Disc(px + 36, yy + 14, 10, rows[i].col);
                    T(px + 60, yy, pw - 80, 25, i == 3 && nHos ? kRed : kTxt, std::string(rows[i].n) + " (x" + std::to_string(rows[i].v) + ")");
                }
                const float ty = ry + rs + 24;
                Button("b1", "Next target", 30, ty, 460, 80, [](Ctx&, int) { ++pick; });
                Button("b2", tgLocked ? "Unlock outline" : "Lock outline on target", 510, ty, 460, 80, [this, tgRef, tgLocked](Ctx&, int) {
                    if (tgLocked) { olLock_ = Ref{}; say("OUTLINE UNLOCKED"); return; }
                    if (!Valid(tgRef)) { say("NOBODY IN RANGE"); return; }
                    olLock_ = tgRef;
                    say("TARGET OUTLINED THROUGH WALLS");
                }, tgLocked ? kAcc : 0x1D1730);
                Toggle("t1", "radar.outline", "Highlight bodies", 30, ty + 94, 940, 86);
                Cycle("t2", "radar.pulse", "Show", 30, ty + 192, 940, 86);
                Cycle("t3", "radar.outlinewho", "Who", 30, ty + 290, 940, 86);
                Slider("s1", "leo9.esprange", "Radar range", 50, ty + 400, 900, " m", 1.0f);
            } else if (tabR == 1) {
                T(40, top0, 600, 30, kTxt, "Nearest in " + std::to_string(static_cast<int>(range)) + " m", 0, true);
                const int rows = std::max(4, static_cast<int>((H - 120 - (top0 + 60)) / 92));
                for (int i = 0; i < rows && i < static_cast<int>(dots.size()); ++i) {
                    const Dot& d = dots[static_cast<std::size_t>(i)];
                    const float yy = top0 + 60 + i * 92;
                    R(30, yy, 940, 80, kPanel, 1, 14);
                    Disc(72, yy + 40, 14, colOf(d.kind));
                    T(105, yy + 22, 470, 27, kTxt, d.name);
                    T(560, yy + 22, 180, 27, kSub, std::to_string(static_cast<int>(d.dist)) + " m", 2);
                    T(760, yy + 22, 180, 27, d.hp > 50 ? kGreen : d.hp > 0 ? kYellow : kRed, Pct(static_cast<float>(d.hp)), 2);
                }
                if (dots.empty()) T(40, top0 + 80, 900, 27, kSub, "Nothing in range");
            } else {
                Toggle("k0", "radar.outline", "Highlight bodies", 30, top0, 940, 86);
                Toggle("k1", "misc.pedesp", "ESP labels over people", 30, top0 + 100, 940, 86);
                Toggle("k2", "leo9.esphp", "Health bars", 30, top0 + 200, 940, 86);
                Toggle("k3", "leo9.espweapon", "Weapon in hand", 30, top0 + 300, 940, 86);
                Toggle("k4", "leo9.esprel", "Police / enemy / friend", 30, top0 + 400, 940, 86);
                Toggle("k5", "leo9.espsnap", "Snap lines", 30, top0 + 500, 940, 86);
                Slider("k7", "leo9.esprange", "Range", 50, top0 + 715, 900, " m", 1.0f);
                Slider("k8", "leo9.espmax", "Most people drawn", 50, top0 + 835, 900, "", 1.0f);
            }
            Foot("VYNE RADAR+ v1.0", "Live", kGreen);
        } else {
            Header("AUTOVY", "Vehicle Diagnostics & Control", false, y0);
            Tabs({"Overview", "Condition", "Mods", "Telemetry"}, tabA, y0 + 165);
            const float top0 = y0 + 280;
            const pa::CarInfo* ci = haveCar ? pa::Car(A::GET_ENTITY_MODEL(car)) : nullptr;
            const float eng = haveCar ? std::clamp(A::GET_VEHICLE_ENGINE_HEALTH(car) / 10.0f, 0.0f, 100.0f) : 0.0f;
            const float body = haveCar ? std::clamp(A::GET_VEHICLE_BODY_HEALTH(car) / 10.0f, 0.0f, 100.0f) : 0.0f;
            const float tank = haveCar ? std::clamp(A::GET_VEHICLE_PETROL_TANK_HEALTH(car) / 10.0f, 0.0f, 100.0f) : 0.0f;
            int tyres = 0, wins = 0;
            if (haveCar) {
                for (int w : {0, 1, 4, 5}) tyres += A::IS_VEHICLE_TYRE_BURST(car, w, false) ? 0 : 1;
                for (int w = 0; w < 4; ++w) wins += A::IS_VEHICLE_WINDOW_INTACT(car, w) ? 1 : 0;
            }
            const bool locked = haveCar && A::GET_VEHICLE_DOOR_LOCK_STATUS(car) >= 2;
            const auto needCar = [](Ctx& cc) { if (!cc.inVehicle) { say("GET IN THE CAR FIRST"); return false; } return true; };
            const auto Actions = [&](float x, float y, float w) {
                T(x, y, w, 28, kTxt, "Quick Actions", 0, true);
                Button("q1", "Repair Vehicle", x, y + 50, w, 76, [=](Ctx& cc, int) { if (needCar(cc)) RunFeat("veh.repair"), say("REPAIRED"); });
                Button("q2", "Clean Vehicle", x, y + 138, w, 76, [=](Ctx& cc, int) { if (needCar(cc)) RunFeat("veh.clean"), say("CLEANED"); });
                Button("q3", "Flip Vehicle", x, y + 226, w, 76, [=](Ctx& cc, int) { if (needCar(cc)) RunFeat("veh.flip"), say("BACK ON ITS WHEELS"); });
                Button("q4", locked ? "Unlock Vehicle" : "Lock Vehicle", x, y + 314, w, 76, [car, locked](Ctx&, int) {
                    if (!Valid(car)) { say("NO CAR"); return; }
                    A::SET_VEHICLE_DOORS_LOCKED(car, locked ? 1 : 2);
                    say(locked ? "UNLOCKED" : "LOCKED");
                });
            };
            if (tabA == 0) {
                R(30, top0, 560, 300, kPanel, 1, 18);
                if (ci && ci->len) { S.img = true, S.model = A::GET_ENTITY_MODEL(car), S.ix = 62, S.iy = top0 + 11, S.iw = 496, S.ih = 279; }
                else T(30, top0 + 130, 560, 27, kSub, haveCar ? "No picture for this one" : "Get in a car", 1);
                R(610, top0, 360, 300, kPanel, 1, 18);
                const struct { const char* k; std::string v; unsigned col; } info[] = {
                    {"Vehicle", ci ? ci->name : haveCar ? "Unknown" : "-", kAcc2},
                    {"Make", ci && !ci->make.empty() ? ci->make : "-", kTxt},
                    {"Class", ci ? ci->cls : "-", kTxt},
                    {"Speed", std::to_string(static_cast<int>(kmh)) + " km/h", kTxt},
                    {"Rated", ci && ci->top > 0 ? std::to_string(static_cast<int>(ci->top * 3.6f)) + " km/h" : "-", kTxt}};
                for (int i = 0; i < 5; ++i) {
                    T(630, top0 + 26 + i * 52, 140, 25, kSub, info[i].k);
                    T(745, top0 + 26 + i * 52, 220, 25, info[i].col, info[i].v);
                }
                const float gy = top0 + 330;
                R(30, gy, 940, 300, kPanel, 1, 18);
                const float maxKmh = std::max(160.0f, ci && ci->top > 0 ? ci->top * 3.6f * 1.15f : 250.0f);
                Gauge(147, gy + 125, 82, kmh / maxKmh, std::to_string(static_cast<int>(kmh)), "KM/H", "Speed", kBlue);
                Gauge(382, gy + 125, 82, eng / 100, Pct(eng), "", "Engine", eng > 60 ? kGreen : eng > 30 ? kYellow : kRed);
                Gauge(617, gy + 125, 82, body / 100, Pct(body), "", "Body", body > 60 ? kGreen : body > 30 ? kYellow : kRed);
                Gauge(852, gy + 125, 82, tank / 100, Pct(tank), "", "Fuel tank", tank > 60 ? kGreen : tank > 30 ? kYellow : kRed);
                Actions(30, gy + 330, 940);
            } else if (tabA == 1) {
                R(30, top0, 940, 420, kPanel, 1, 18);
                T(55, top0 + 20, 600, 28, kTxt, "Vehicle Condition", 0, true);
                const struct { const char* n; float v; } cond[] = {{"Engine", eng}, {"Body", body}, {"Fuel tank", tank}, {"Tyres", tyres * 25.0f}, {"Windows", wins * 25.0f}};
                for (int i = 0; i < 5; ++i) {
                    const float yy = top0 + 80 + i * 66;
                    T(55, yy, 220, 26, kTxt, cond[i].n);
                    R(280, yy + 10, 520, 14, 0x3A3352, 1, 7);
                    R(280, yy + 10, std::max(14.0f, 520 * cond[i].v / 100), 14, cond[i].v > 60 ? kGreen : cond[i].v > 30 ? kYellow : kRed, 1, 7);
                    T(810, yy, 140, 26, cond[i].v > 60 ? kGreen : cond[i].v > 30 ? kYellow : kRed, haveCar ? Pct(cond[i].v) : "-", 2);
                }
                T(55, top0 + 438, 900, 25, kSub, haveCar ? (locked ? "Doors locked" : "Doors unlocked") : "No car");
                Actions(30, top0 + 490, 940);
            } else if (tabA == 2) {
                Toggle("m1", "veh.grip", "Super grip", 30, top0, 460, 82);
                Toggle("m2", "veh.nitro", "Nitro (Shift/horn)", 510, top0, 460, 82);
                Toggle("m3", "veh.god", "Indestructible", 30, top0 + 94, 460, 82);
                Toggle("m4", "veh.autorepair", "Auto repair", 30 + 480, top0 + 94, 460, 82);
                Toggle("m5", "veh.autoflip", "Auto flip", 30, top0 + 188, 460, 82);
                Toggle("m6", "veh.nolimit", "No speed limit", 510, top0 + 188, 460, 82);
                Toggle("m7", "veh.seatbelt", "Never fly out", 30, top0 + 282, 460, 82);
                Toggle("m8", "leo.speedo", "HUD speedo", 510, top0 + 282, 460, 82);
                Slider("m9", "veh.accel", "Acceleration", 50, top0 + 400, 900, "x", 1.01f);
                Slider("m10", "veh.brakes", "Brakes", 50, top0 + 510, 900, "x", 1.01f);
                Slider("m11", "veh.power", "Engine power", 50, top0 + 620, 900, "x", 1.01f);
                Button("m12", "NITRO BURST (2 s)", 30, top0 + 740, 940, 80, [this](Ctx& cc, int) {
                    if (!cc.inVehicle) { say("GET IN THE CAR FIRST"); return; }
                    AutovyNitro(2000), say("NITRO");
                }, 0x3A1E5A);
            } else {
                const struct { const char* n; std::string v; } tel[] = {
                    {"Speed now", std::to_string(static_cast<int>(kmh)) + " km/h  /  " + std::to_string(static_cast<int>(kmh / 1.609f)) + " mph"},
                    {"Top this drive", std::to_string(static_cast<int>(sessTop)) + " km/h"},
                    {"Rated top speed", ci && ci->top > 0 ? std::to_string(static_cast<int>(ci->top * 3.6f)) + " km/h" : "-"},
                    {"0-100 km/h (best)", best0100 > 0 ? std::to_string(best0100).substr(0, 4) + " s" : "stop, then floor it"},
                    {"0-100 km/h (last)", t0100 > 0 ? std::to_string(t0100).substr(0, 4) + " s" : "-"},
                    {"Distance this drive", std::to_string(static_cast<int>(dist)) + " m"}};
                for (int i = 0; i < 6; ++i) {
                    const float yy = top0 + i * 100;
                    R(30, yy, 940, 86, kPanel, 1, 14);
                    T(55, yy + 26, 420, 27, kSub, tel[i].n);
                    T(470, yy + 26, 475, 27, kTxt, tel[i].v, 2, true);
                }
                Button("tr", "Reset", 30, top0 + 620, 940, 80, [](Ctx&, int) { sessTop = 0, dist = 0, best0100 = 0, t0100 = 0; say("TELEMETRY RESET"); });
            }
            Foot("VYNE AUTOVY v1.0", haveCar ? "Connected" : "No car", haveCar ? kAcc2 : kRed);
        }
    }
    wds = std::move(W);
    bool found = false;
    for (const Wd& w : wds) if (w.id == fid) found = true;
    if (!found) fid.clear();
    {
        std::lock_guard<std::mutex> g(pa::m);
        pa::view = std::move(v);
        pa::scene = std::move(S);
    }
    ++pa::ver;
    ++pa::sceneVer;
}
