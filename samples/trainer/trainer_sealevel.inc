float seaNow_ = 0;
std::uint64_t seaAt_ = 0, seaLook_ = 0;
unsigned long long seaMgr_ = 0, seaArr_ = 0;
bool seaWet_ = false, seaBad_ = false, seaMine_ = false;
std::vector<seaplan::Quad> seaQ0_, seaQ1_;
std::vector<seaplan::Cell> seaG0_, seaG1_;
static bool SeaPut(void* d, const void* s, std::size_t n) { __try { std::memcpy(d, s, n); return true; } __except (1) { return false; } }
static bool SeaHeight(float v) {
    if (!mny::Base()) return false;
    __try {
        mny::Fn<void(*)(float)>(mny_rva::fn_set_water_height_offset)(v);
        *reinterpret_cast<float*>(mny::Base() + mny_rva::water_level_vfx) = v;
        return true;
    } __except (1) { return false; }
}
bool SeaFind(unsigned long long& mgr, unsigned long long& arr, int& n) {
    unsigned char ready = 0; unsigned short c[2] = {};
    if (!mny::Base() || !vicat::QuietRead(&mgr, reinterpret_cast<unsigned long long>(mny::Base()) + mny_rva::water_manager_ptr, 8) || !mny::Ok(mgr)) return false;
    if (!vicat::QuietRead(&ready, mgr + 0x130, 1) || ready != 1 || !vicat::QuietRead(&arr, mgr, 8) || !mny::Ok(arr) || !vicat::QuietRead(c, mgr + 8, 4)) return false;
    n = c[0];
    return c[0] > 0 && c[0] <= c[1] && c[1] <= 7232;
}
bool SeaWrite(const std::vector<seaplan::Quad>& q, const std::vector<seaplan::Quad>& was, const std::vector<seaplan::Cell>& g, const std::vector<seaplan::Cell>& gwas) {
    bool ok = true;
    for (std::size_t i = 0; i < q.size() && ok; ++i)
        if (std::memcmp(&q[i], &was[i], 44)) ok = SeaPut(reinterpret_cast<void*>(seaArr_ + i * 44), &q[i], 44);
    for (std::size_t i = 0; i < g.size() && ok; ++i)
        if (std::memcmp(&g[i], &gwas[i], 12)) ok = SeaPut(reinterpret_cast<void*>(seaMgr_ + 0x138 + i * 12), &g[i], 12);
    const unsigned char again = 0;
    SeaPut(reinterpret_cast<void*>(seaMgr_ + 0xC150), &again, 1);
    return ok;
}
void SeaLand(bool wet) {
    unsigned long long mgr = 0, arr = 0; int n = 0;
    if (!SeaFind(mgr, arr, n)) return;
    const bool same = mgr == seaMgr_ && arr == seaArr_ && static_cast<std::size_t>(n) == seaQ0_.size();
    if (seaWet_ && !same) seaWet_ = false, seaQ0_.clear();
    if (wet == seaWet_) return;
    if (!wet) {
        seaWet_ = false;
        Log(std::string("trainer: sea level: land water taken away") + (SeaWrite(seaQ0_, seaQ1_, seaG0_, seaG1_) ? "" : " (write refused)"));
        return;
    }
    if (seaBad_) return;
    seaMgr_ = mgr, seaArr_ = arr;
    seaQ0_.resize(static_cast<std::size_t>(n)), seaG0_.resize(seaplan::kCells);
    if (!vicat::SnapRead(seaQ0_.data(), arr, seaQ0_.size() * 44) || !vicat::SnapRead(seaG0_.data(), mgr + 0x138, seaplan::kCells * 12u)) { seaQ0_.clear(); return; }
    seaQ1_ = seaQ0_, seaG1_ = seaG0_;
    const int whole = seaplan::Flood(seaQ1_.data(), n, seaG1_.data());
    if (whole < 3000) {
        seaBad_ = true, seaQ0_.clear();
        Log("trainer: sea level: the water table is not the known one, the land stays dry (" + std::to_string(whole) + ")");
        return;
    }
    seaWet_ = true;
    const bool ok = SeaWrite(seaQ1_, seaQ0_, seaG1_, seaG0_);
    Log("trainer: sea level: " + std::to_string(whole) + " of " + std::to_string(seaplan::kCells) + " map squares are sea now" + (ok ? "" : " (write refused)"));
}
float seaMap_[4] = {};
bool seaLit_ = false;
void SeaLight(bool on) {
    if (!mny::Base()) return;
    const unsigned long long at = reinterpret_cast<unsigned long long>(mny::Base()) + 0x0A91D74Cu;
    float now[4] = {};
    if (!vicat::QuietRead(now, at, 16)) return;
    const float spot[4] = {seaMap_[0] * 1e-4f, seaMap_[1] * 1e-4f, 0.4326171875f, 0.5326704545f};
    const bool ours = seaLit_ && !std::memcmp(now, spot, 16);
    if (!on) {
        if (ours) SeaPut(reinterpret_cast<void*>(at), seaMap_, 16), Log("trainer: sea level: the water light map is the game's own again");
        seaLit_ = false;
        return;
    }
    if (ours) return;
    if (!(now[0] > 1e-5f && now[0] < 1e-3f && now[1] < -1e-6f && now[1] > -1e-3f && now[2] > 0.0f && now[2] < 1.0f && now[3] > 0.0f && now[3] < 1.0f)) return;
    std::memcpy(seaMap_, now, 16);
    const float want[4] = {now[0] * 1e-4f, now[1] * 1e-4f, spot[2], spot[3]};
    if (!SeaPut(reinterpret_cast<void*>(at), want, 16)) return;
    if (!seaLit_) Log("trainer: sea level: flooded land is lit like the sea now");
    seaLit_ = true;
}
void SeaTick() {
    const std::uint64_t now = GetTickCount64();
    const float dt = std::min(0.1f, static_cast<float>(now - seaAt_) / 1000.0f);
    seaAt_ = now;
    const Feature* lv = Find("sea.level");
    if (!lv || (lv->f == 0 && seaNow_ == 0 && !seaMine_ && !seaWet_ && !seaLit_)) return;
    const Feature* sp = Find("sea.speed"); const Feature* land = Find("sea.land");
    const float step = sp && sp->f > 0 ? std::max(sp->f, std::fabs(lv->f - seaNow_) / 8.0f) * dt : 1000.0f;
    seaNow_ += std::clamp(lv->f - seaNow_, -step, step);
    seaMine_ = seaNow_ != 0 || lv->f != 0;
    SeaHeight(seaNow_);
    const bool wet = seaNow_ > 0.05f && land && land->on;
    if (wet != seaWet_ || now - seaLook_ > 1000) seaLook_ = now, SeaLand(wet);
    SeaLight(seaWet_);
}
