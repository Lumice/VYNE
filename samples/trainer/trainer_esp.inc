std::vector<char> olSee_, olGot_;
std::vector<pedmesh::Span> olSpans_;
bool hlSaid_ = false;
static constexpr std::uint32_t kHlCol[6] = {0x3CDCFFu, 0xFFFFFFu, 0x50FF82u, 0xFF4646u, 0xB478FFu, 0xFFC83Cu};
static bool OlRead(void* d, unsigned long long s, std::size_t n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(s), d, n, &got) && got == n;
}
bool OlView(pedmesh::View& v) {
    const Vec3 cam = exists_("GET_FINAL_RENDERED_CAM_COORD") ? A::GET_FINAL_RENDERED_CAM_COORD() : A::GET_GAMEPLAY_CAM_COORD();
    const Vec3 rot = exists_("GET_FINAL_RENDERED_CAM_ROT") ? A::GET_FINAL_RENDERED_CAM_ROT(2) : A::GET_GAMEPLAY_CAM_ROT(2);
    const float k = 1.0f, cp = std::cos(rot.x * k), sp = std::sin(rot.x * k), cy = std::cos(rot.z * k), sy = std::sin(rot.z * k);
    const float f[3] = {-sy * cp, cy * cp, sp}, r[3] = {cy, sy, 0}, u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
    const float c[3] = {cam.x, cam.y, cam.z};
    for (const float wide : {0.25f, 0.1f, 0.03f}) {
        float w[12][3], s[12][2]; int n = 0;
        for (const float z : {4.0f, 12.0f, 40.0f}) for (const float x : {-wide, wide}) for (const float y : {-wide * 0.6f, wide * 0.6f}) {
            for (int i = 0; i < 3; ++i) w[n][i] = c[i] + f[i] * z + r[i] * x * z + u[i] * y * z;
            if (!A::GET_SCREEN_COORD_FROM_WORLD_COORD(V(w[n][0], w[n][1], w[n][2]), reinterpret_cast<std::uint64_t>(&s[n][0]), reinterpret_cast<std::uint64_t>(&s[n][1]))) break;
            ++n;
        }
        if (n == 12 && pedmesh::FitView(w, s, 12, c, r, f, u, v)) return true;
    }
    return false;
}
void OutlineTick() {
    const Feature* f = Find("radar.outline");
    const bool all = f && f->on, lockOn = Valid(olLock_) && A::DOES_ENTITY_EXIST(olLock_);
    if ((!all && !lockOn) || !Valid(ctx_.ped)) { olPeds_.clear(); olSee_.clear(); olGot_.clear(); return; }
    const unsigned long long now = GetTickCount64();
    const Feature* rf = Find("leo9.esprange"); const Feature* who = Find("radar.outlinewho"); const Feature* show = Find("radar.pulse");
    const Feature* col = Find("esp.hlcolour"); const Feature* sty = Find("esp.hlstyle");
    const float range = rf ? static_cast<float>(std::max(20, rf->i)) : 60.0f;
    const int c = std::clamp(col ? col->i : 0, 0, 5), when = show ? show->i : 0;
    if (now >= olListAt_) {
        olListAt_ = now + 250;
        pedmesh::SetReader(&OlRead);
        olPeds_.clear(); olSee_.clear(); olGot_.clear();
        const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, true);
        const auto add = [&](const Ref& r) {
            const Vec3 p = A::GET_ENTITY_COORDS(r, true);
            const float dx = p.x - me.x, dy = p.y - me.y, dz = p.z - me.z;
            const int kind = who && who->i == 1 ? EspKind(r) : 0;
            if (who && who->i == 1 && kind == 0 && !(lockOn && Same(r, olLock_))) return;
            olPeds_.push_back({r, std::sqrt(dx * dx + dy * dy + dz * dz), kind});
        };
        if (all) for (const Ref& r : Nearby(ctx_, SHVI_ENTITY_PED, range, false)) if (Valid(r) && !Same(r, ctx_.ped) && !A::IS_ENTITY_DEAD(r)) add(r);
        if (lockOn && std::none_of(olPeds_.begin(), olPeds_.end(), [&](const OlPed& o) { return Same(o.r, olLock_); })) add(olLock_);
        std::sort(olPeds_.begin(), olPeds_.end(), [](const OlPed& a, const OlPed& b) { return a.dist < b.dist; });
        if (olPeds_.size() > 24) olPeds_.resize(24);
        int full = 0, light = 0;
        for (const OlPed& o : olPeds_) {
            olSee_.push_back(when == 0 || A::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(ctx_.ped, o.r, true, false));
            void* e = shvi::entity_ptr(o.r); void* s = e ? posesync::SkeletonOf(e) : nullptr;
            const int got = s ? pedmesh::Prepare(reinterpret_cast<unsigned long long>(e), reinterpret_cast<unsigned long long>(s)) : 0;
            olGot_.push_back(static_cast<char>(got)); full += got == 2; light += got == 1;
        }
        static std::uint64_t sayAt = 0;
        if (!olPeds_.empty() && now > sayAt) {
            sayAt = now + (hlSaid_ ? 60000 : 3000); hlSaid_ = true;
            const pedmesh::Stats st = pedmesh::Now(); pedmesh::View v;
            char b[190]; std::snprintf(b, sizeof(b), "trainer: esp: %zu people: %d by what they wear, %d by the far-away body, %d models read, %d waiting, %d not readable, view %s, %zu pieces, %.2f ms",
                                       olPeds_.size(), full, light, st.models, st.waiting, st.failed, OlView(v) ? "ok" : "NOT FOUND", olSpans_.size(), olMs_); Log(b);
        }
    }
    olSpans_.clear();
    if (olPeds_.empty()) return;
    pedmesh::View view;
    if (!OlView(view)) return;
    LARGE_INTEGER t0, t1, hz; QueryPerformanceCounter(&t0);
    pedmesh::Begin();
    for (std::size_t n = 0; n < olPeds_.size() && n < olGot_.size(); ++n) {
        const OlPed& o = olPeds_[n];
        if (!olGot_[n] || (when == 1 && !olSee_[n]) || (when == 2 && olSee_[n]) || !A::DOES_ENTITY_EXIST(o.r)) continue;
        void* e = shvi::entity_ptr(o.r); void* s = e ? posesync::SkeletonOf(e) : nullptr;
        if (!s) continue;
        float m[12];
        const Vec3 at = A::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(o.r, V(0, 0, 0));
        for (int k = 0; k < 3; ++k) {
            const Vec3 q = A::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(o.r, V(k == 0 ? 8.0f : 0.0f, k == 1 ? 8.0f : 0.0f, k == 2 ? 8.0f : 0.0f));
            m[k * 3] = (q.x - at.x) / 8, m[k * 3 + 1] = (q.y - at.y) / 8, m[k * 3 + 2] = (q.z - at.z) / 8;
        }
        m[9] = at.x, m[10] = at.y, m[11] = at.z;
        pedmesh::Add(reinterpret_cast<unsigned long long>(e), reinterpret_cast<unsigned long long>(s), m, view, o.dist);
    }
    pedmesh::End(olSpans_);
    static constexpr std::uint32_t kStrong[3] = {0x80u, 0x4Cu, 0xC8u};
    const std::uint32_t rgba = (kHlCol[c] << 8) | kStrong[std::clamp(sty ? sty->i : 0, 0, 2)];
    for (const pedmesh::Span& q : olSpans_) leo9Rects_.push_back({q.x, q.y, q.w, q.h, rgba});
    QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&hz);
    olMs_ = olMs_ * 0.95 + 0.05 * 1000.0 * static_cast<double>(t1.QuadPart - t0.QuadPart) / static_cast<double>(hz.QuadPart);
}
double olMs_ = 0;
int EspKind(const Ref& r) {
    if (A::IS_PED_A_PLAYER(r)) return 3;
    if (A::IS_PED_IN_COMBAT(r, ctx_.ped)) return 2;
    const char* nm = PedName(ModelOf(r)); const std::string n = nm ? nm : "";
    for (const char* k : {"cop", "sheriff", "police", "swat", "trooper"}) if (n.find(k) != std::string::npos) return 1;
    return 0;
}
static std::string EspName(const char* model, int kind) {
    if (kind == 3) return "Player";
    const std::string n = model ? model : "";
    const auto has = [&](const char* p) { return n.rfind(p, 0) == 0; };
    if (!has("player_") && !has("cs_") && !has("csb_") && !has("ig_")) {
        if (kind == 1) return "Police";
        if (has("g_")) return "Gang member";
        if (has("s_")) return "Worker";
        return kind == 2 ? "Hostile" : "Civilian";
    }
    std::string out; std::size_t at = n.find('_') + 1;
    while (at < n.size()) {
        std::size_t e = n.find('_', at); if (e == std::string::npos) e = n.size();
        std::string w = n.substr(at, e - at); at = e + 1;
        if (w.empty() || w.find_first_not_of("0123456789") == std::string::npos) continue;
        w[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(w[0])));
        out += (out.empty() ? "" : " ") + w;
    }
    return out.empty() ? "Character" : out;
}
