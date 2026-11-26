#include <Geode/Geode.hpp>
#include <Geode/modify/SecretLayer.hpp>
#include <Geode/modify/SecretLayer2.hpp>
#include <Geode/modify/SecretLayer4.hpp>
#include <algorithm>
#include <functional>

using namespace geode::prelude;

// ---------------------------------------------------------------
// CÓDIGOS POR VAULT  ->  {código, info del botón (i)}
// Ids: "vault" (The Vault), "secrets" (Vault of Secrets),
//      "chamber" (Chamber of Time). El Wraith (morado) NO se toca.
// Códigos especiales: "@username" y "@stars" se rellenan solos.
// ---------------------------------------------------------------
struct VaultCode {
    std::string code;
    std::string info;
};

static std::vector<VaultCode> const& codesFor(std::string const& vault) {
    static std::vector<VaultCode> theVault = {
        {"spooky", "Shy Guy icon."},
        {"lenny", "Lenny icon."},
        {"mule", "Ship icon."},
        {"blockbite", "UFO icon."},
        {"neverending", "UFO icon."},
        {"ahead", "Wave icon."},
        {"robotop", "Robot icon."},
        {"gandalfpotter", "Trail."},
        {"sparky", "1 Secret Coin."},
        {"finalboss", "Swing Copter icon."},
        {"@username", "Enter your own username. Unlocks the Eye icon."},
    };
    static std::vector<VaultCode> secrets = {
        {"thechallenge", "Unlocks The Challenge, the Vault Keeper's secret level (playing it costs 200 diamonds)."},
        {"brainpower", "Brain icon."},
        {"octocube", "Octopus icon."},
        {"seven", "Finn (Adventure Time) icon."},
        {"d4shg30me7ry", "New icon."},
        {"thechickenisready", "Ship icon."},
        {"thechickenisonfire", "Swamp green secondary color."},
        {"gimmiethecolor", "Dark red primary color."},
        {"@stars", "Enter your current star count. Unlocks a secret icon."},
    };
    static std::vector<VaultCode> chamber = {
        {"volcano", "Wave icon."},
        {"river", "Dark green secondary color."},
        {"silence", "Color blend cube icon."},
        {"darkness", "Monster face icon."},
        {"hunger", "Bigmouth cube icon."},
        {"backontrack", "Spider icon."},
        {"givemehelper", "Vortex helmet robot icon."},
    };
    if (vault == "secrets") return secrets;
    if (vault == "chamber") return chamber;
    return theVault;
}

static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

// código real que se escribe en el vault
static std::string resolveCode(std::string const& code) {
    if (code == "@username") {
        std::string name = GJAccountManager::get()->m_username.c_str();
        if (name.empty()) name = GameManager::get()->m_playerName.c_str();
        return name;
    }
    if (code == "@stars") {
        return std::to_string(GameStatsManager::get()->getStat("6"));
    }
    return code;
}

static std::string displayName(std::string const& code) {
    if (code == "@username") return "Your username";
    if (code == "@stars") return "Your stars";
    return code;
}

static std::string usedKey(std::string const& vault) {
    return "used-" + vault;
}

static bool isUsed(std::string const& vault, std::string const& code) {
    auto used = Mod::get()->getSavedValue<std::vector<std::string>>(usedKey(vault));
    return std::find(used.begin(), used.end(), code) != used.end();
}

// si lo escribes a mano también cuenta como usado
static void markTyped(std::string const& vault, std::string typed) {
    auto lower = toLower(typed);
    for (auto const& c : codesFor(vault)) {
        if (toLower(resolveCode(c.code)) != lower) continue;
        if (isUsed(vault, c.code)) return;
        auto used = Mod::get()->getSavedValue<std::vector<std::string>>(usedKey(vault));
        used.push_back(c.code);
        Mod::get()->setSavedValue(usedKey(vault), used);
        return;
    }
}

// ---------------------------------------------------------------
// POPUP con tantas páginas como hagan falta
// ---------------------------------------------------------------
class CodesPopup : public Popup<std::string, std::function<void(std::string const&)>> {
protected:
    static constexpr size_t PER_PAGE = 5;

    std::string m_vault;
    std::function<void(std::string const&)> m_redeem;
    CCNode* m_list = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    size_t m_page = 0;

    size_t pageCount() const {
        auto n = codesFor(m_vault).size();
        return std::max<size_t>(1, (n + PER_PAGE - 1) / PER_PAGE);
    }

    bool setup(std::string vault, std::function<void(std::string const&)> cb) override {
        m_vault = std::move(vault);
        m_redeem = std::move(cb);
        this->setTitle("Vault Codes");

        auto size = m_mainLayer->getContentSize();

        m_list = CCNode::create();
        m_mainLayer->addChild(m_list);

        auto nav = CCMenu::create();
        nav->setPosition({0, 0});
        m_mainLayer->addChild(nav);

        auto left = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto leftBtn = CCMenuItemSpriteExtra::create(left, this, menu_selector(CodesPopup::onPrev));
        leftBtn->setPosition({size.width / 2 - 80, 25});
        nav->addChild(leftBtn);

        auto right = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        right->setFlipX(true);
        auto rightBtn = CCMenuItemSpriteExtra::create(right, this, menu_selector(CodesPopup::onNext));
        rightBtn->setPosition({size.width / 2 + 80, 25});
        nav->addChild(rightBtn);

        m_pageLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_pageLabel->setScale(.6f);
        m_pageLabel->setPosition({size.width / 2, 25});
        m_mainLayer->addChild(m_pageLabel);

        this->refresh();
        return true;
    }

    void refresh() {
        m_list->removeAllChildren();
        auto size = m_mainLayer->getContentSize();
        auto const& codes = codesFor(m_vault);

        m_pageLabel->setString(fmt::format("Page {}/{}", m_page + 1, pageCount()).c_str());

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_list->addChild(menu);

        for (size_t i = 0; i < PER_PAGE; i++) {
            size_t idx = m_page * PER_PAGE + i;
            if (idx >= codes.size()) break;
            float y = size.height - 65.f - i * 32.f;

            auto label = CCLabelBMFont::create(displayName(codes[idx].code).c_str(), "goldFont.fnt");
            label->setScale(.6f);
            label->setAnchorPoint({0, .5f});
            label->setPosition({20, y});
            m_list->addChild(label);

            auto infoSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
            infoSpr->setScale(.6f);
            auto infoBtn = CCMenuItemSpriteExtra::create(infoSpr, this, menu_selector(CodesPopup::onInfo));
            infoBtn->setTag(static_cast<int>(idx));
            infoBtn->setPosition({20 + label->getScaledContentWidth() + 16, y});
            menu->addChild(infoBtn);

            bool used = isUsed(m_vault, codes[idx].code);
            auto spr = ButtonSprite::create(used ? "Used" : "Get", 50, true, "goldFont.fnt",
                                            used ? "GJ_button_04.png" : "GJ_button_01.png",
                                            25.f, .7f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(CodesPopup::onGet));
            btn->setTag(static_cast<int>(idx));
            btn->setEnabled(!used);
            btn->setPosition({size.width - 50, y});
            menu->addChild(btn);
        }
    }

    void onInfo(CCObject* sender) {
        auto idx = static_cast<CCNode*>(sender)->getTag();
        auto const& c = codesFor(m_vault)[idx];
        FLAlertLayer::create("Code Info", c.info, "OK")->show();
    }

    void onGet(CCObject* sender) {
        auto idx = static_cast<CCNode*>(sender)->getTag();
        auto code = resolveCode(codesFor(m_vault)[idx].code);
        auto redeem = m_redeem;
        this->onClose(nullptr);
        redeem(code); // escribe el código y lo canjea
    }

    void onPrev(CCObject*) {
        if (m_page > 0) { m_page--; refresh(); }
    }

    void onNext(CCObject*) {
        if (m_page + 1 < pageCount()) { m_page++; refresh(); }
    }

public:
    static CodesPopup* create(std::string vault, std::function<void(std::string const&)> cb) {
        auto ret = new CodesPopup();
        if (ret->initAnchored(340.f, 250.f, std::move(vault), std::move(cb))) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

static void addCodesButton(CCLayer* layer, SEL_MenuHandler handler) {
    auto winSize = CCDirector::get()->getWinSize();
    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    auto spr = ButtonSprite::create("Codes", 60, true, "goldFont.fnt", "GJ_button_01.png", 30.f, .8f);
    auto btn = CCMenuItemSpriteExtra::create(spr, layer, handler);
    btn->setPosition({winSize.width - 55, winSize.height - 25});
    menu->addChild(btn);
    layer->addChild(menu, 100);
}

// ---------------------------------------------------------------
// HOOKS (el Wraith es SecretLayer5: no se toca)
// Si algún vault no coincide, cambia el id ("vault"/"secrets"/"chamber")
// ---------------------------------------------------------------
class $modify(VaultLayerHook, SecretLayer) {
    bool init() {
        if (!SecretLayer::init()) return false;
        addCodesButton(this, menu_selector(VaultLayerHook::onCodes));
        return true;
    }
    void onCodes(CCObject*) {
        CodesPopup::create("vault", [this](std::string const& code) {
            m_searchInput->setString(code);
            this->onSubmit(nullptr);
        })->show();
    }
    void onSubmit(CCObject* sender) {
        if (m_searchInput) markTyped("vault", m_searchInput->getString());
        SecretLayer::onSubmit(sender);
    }
};

class $modify(SecretsLayerHook, SecretLayer2) {
    bool init() {
        if (!SecretLayer2::init()) return false;
        addCodesButton(this, menu_selector(SecretsLayerHook::onCodes));
        return true;
    }
    void onCodes(CCObject*) {
        CodesPopup::create("secrets", [this](std::string const& code) {
            m_searchInput->setString(code);
            this->onSubmit(nullptr);
        })->show();
    }
    void onSubmit(CCObject* sender) {
        if (m_searchInput) markTyped("secrets", m_searchInput->getString());
        SecretLayer2::onSubmit(sender);
    }
};

class $modify(ChamberLayerHook, SecretLayer4) {
    bool init() {
        if (!SecretLayer4::init()) return false;
        addCodesButton(this, menu_selector(ChamberLayerHook::onCodes));
        return true;
    }
    void onCodes(CCObject*) {
        CodesPopup::create("chamber", [this](std::string const& code) {
            m_searchInput->setString(code);
            this->onSubmit(nullptr);
        })->show();
    }
    void onSubmit(CCObject* sender) {
        if (m_searchInput) markTyped("chamber", m_searchInput->getString());
        SecretLayer4::onSubmit(sender);
    }
};
