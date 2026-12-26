static const std::vector<std::string>& Tips() {
    static const std::vector<std::string> t = {
        "Press {quick} and type part of a name to find any feature, car, gun or place.",
        "Press {quick}, type fuel, maxout, heal or tp beach, then press Enter.",
        "Press {quick} and type me to turn back into yourself.",
        "Press {quick} and type spawnped cop x5 to spawn five cops.",
        "Type riot, attackme or zombies in the quick bar to start trouble. calm stops it.",
        "Mark a row and press {bind} to put it on any key you like.",
        "Mark a row and press {fav} to add it to your Favourites page.",
        "{browse} opens the preview browser for clothes, cars and people.",
        "Every key of this menu can be changed in Settings, for keyboard and controller.",
        "Pick another look for this menu in Appearance.",
        "The real mechanic menu opens anywhere. Sit in a car or on a bike first.",
        "Everything in the mechanic menu is free. It takes no money from you.",
        "The mechanic menu has extra tabs with more rims, tyres and liveries.",
        "Suspension, camber and wheel spacing are in the mechanic menu too.",
        "Stuck in the mechanic screen? Get unstuck puts you back in the car.",
        "The game's own wardrobe opens anywhere, with everything unlocked.",
        "The barber and the tattoo shop open right where you stand.",
        "Turn on Keep my mask on and the game won't take it off.",
        "Nails and body hair come off again in the Avatar Editor.",
        "A game screen won't close? Close game menus shuts it.",
        "A gold star next to a car means a standout, with its own parts and paint.",
        "A gold star next to a gun means a unique, with its own look and name.",
        "Save the car you built and bring it back any time with every part on it.",
        "Copy the handling of a car that drives well and paste it on yours.",
        "In the Gun Editor, press a part to put it on and press it again to take it off.",
        "Saved loadouts keep every gun you carry, with its parts.",
        "Telekinesis: put your gun away, aim to lift a person, attack to pop the head.",
        "Gravity gun: aim at a car to pick it up, then shoot to launch it.",
        "Your gun can shoot a real jet of fire, fireballs, rockets, fireworks, lightning or even cars.",
        "You can turn into any person or animal in the game.",
        "Playing as an animal? Turn on its attacks, then attack. Big ones grab if you hold it.",
        "Set a marker on the map, then teleport straight to it.",
        "Fly mode goes through walls. Hold run to go faster.",
        "Hidden places are spots the game keeps switched off. Load one and go there.",
        "Save any spot you like, give it a name and come back later.",
        "Raise the sea level to flood the map, or lower it to drain the sea.",
        "The game's clock can follow the clock of your computer.",
        "Never wanted keeps the stars and the heat away.",
        "Make a normal save before you change anything in Story.",
        "There are 137 random encounters in Story. Pick one and go there.",
        "Slim Jim and Snap Gun are under Story tools, before the story gives them.",
        "The menu can save your settings by itself and load them when you start.",
        "Turn everything off switches off all the menu has on, in one press.",
        "Mission acting strange? Turn everything off and try it again.",
    };
    return t;
}
static std::string HkBoth1(const HkChord& b) { return b.key || !b.pad ? HkName(b) : HkPadName(b.pad); }
std::string TipText(std::string s) const {
    const std::pair<const char*, int> k[] = {{"{quick}", 1}, {"{browse}", 2}, {"{fav}", 4}, {"{bind}", 5}};
    for (const auto& e : k)
        if (const std::size_t at = s.find(e.first); at != std::string::npos) s.replace(at, std::strlen(e.first), HkBoth1(hkOwn_[e.second]));
    return s;
}
std::vector<int> tipOrder_;
public:
std::string TipNow(std::uint64_t now) {
    if (tipOrder_.empty()) {
        tipOrder_.resize(Tips().size());
        for (std::size_t i = 0; i < tipOrder_.size(); ++i) tipOrder_[i] = static_cast<int>(i);
        std::shuffle(tipOrder_.begin(), tipOrder_.end(), std::mt19937(static_cast<unsigned>(now)));
    }
    return TipText(Tips()[static_cast<std::size_t>(tipOrder_[static_cast<std::size_t>(now / 12000 % tipOrder_.size())])]);
}
private:
