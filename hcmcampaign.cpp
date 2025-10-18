#include "hcmcampaign.h"


template<typename F>
void UnitList::forEach(F f) const {
    Node* curr = head;
    while (curr != nullptr) {
        f(curr->u);
        curr = curr->next;
    }
}

template<typename P>
std::vector<Unit*> UnitList::subset(P pred) const {
    std::vector<Unit*> result;
    Node* curr = head;
    while (curr != nullptr) {
        if (pred(curr->u)) {
            result.push_back(curr->u);
        }
        curr = curr->next;
    }
    return result;
}

inline int maxInt(int a, int b) {
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    return a > b ? a : b; }

// ---- define forEach and subset for UnitList ----
// ---- Army::getBattleField() accessor definition ----
BattleField* Army::getBattleField() const {
    return bf;
}

// ---- Generic helpers and Position ----------------------------

// Finds the index of `val` in a raw array `arr` of length `n`, or –1 if not found.
template<typename T>
int findIndex(const T* arr, int n, const T& val) {
    for (int i = 0; i < n; ++i) {
        if (arr[i] == val) return i;
    }
    return -1;
}

// Finds the index of `val` in a std::vector `v`, or –1 if not found.
template<typename T>
int findIndex(const std::vector<T>& v, const T& val) {
    for (int i = 0; i < (int)v.size(); ++i) {
        if (v[i] == val) return i;
    }
    return -1;
}

// Represents a grid coordinate (row, col).
Position::Position(int r,int c)
  : r_(r), c_(c) {}

// Parse from a string like "(3,5)".
Position::Position(const std::string& s) {
    std::sscanf(s.c_str(), "(%d,%d)", &r_, &c_);
}

int Position::getRow() const               { return r_; }
int Position::getCol() const               { return c_; }
void Position::setRow(int r)               { r_ = r; }
void Position::setCol(int c)               { c_ = c; }
// Return "(r,c)".
std::string Position::str() const          { 
    return "(" + std::to_string(r_) + "," + std::to_string(c_) + ")"; 
}
// Euclidean distance between two positions.
double Position::dist(const Position& p) const {
    double dr = double(r_ - p.r_);
    double dc = double(c_ - p.c_);
    return std::sqrt(dr*dr + dc*dc);
}

// ---- Unit base class -----------------------------------------

// Store quantity, weight, and position for any combat unit.
Unit::Unit(int q,int w,const Position& p)
  : quantity(q), weight(w), pos(p) {}

Unit::~Unit() {}

// Return the unit’s current position.
Position Unit::getPos() const               { return pos; }
// Return how many individuals/vehicles.
int      Unit::getQuantity() const          { return quantity; }
// Scale quantity by factor f (with ceiling and clamp ≥0).
void     Unit::scaleQuantity(double f)      { 
    quantity = std::max(0, int(std::ceil(quantity * f))); 
}
// Scale weight by factor f (with ceiling and clamp ≥0).
void     Unit::scaleWeight(double f)        { 
    weight   = std::max(0, int(std::ceil(weight   * f))); 
}

// ---- Vehicle subclass ---------------------------------------

// Construct with type enum.
Vehicle::Vehicle(int q,int w,const Position& p,VehicleType t)
  : Unit(q,w,p), type(t) {}

// Identify as vehicle.
bool Vehicle::isVehicle() const             { return true; }
VehicleType Vehicle::getType() const        { return type; }

// Compute attack score: (type*304 + q*w + 29)/30 rounded up.
int Vehicle::getAttackScore() const {
    return (int(type)*304 + quantity*weight + 29) / 30;
}

// Stringify all fields.
std::string Vehicle::str() const {
    std::ostringstream oss;
    oss << "Vehicle[vehicleType=" << vehicleTypeToString(type)
        << ",quantity="       << quantity
        << ",weight="         << weight
        << ",position="       << pos.str()
        << "]";
    return oss.str();
}

// ---- Infantry subclass --------------------------------------

// Construct and immediately apply the quantity‐adjustment rule.
Infantry::Infantry(int q,int w,const Position& p,InfantryType t)
  : Unit(q,w,p), type(t) {
    applyRule();
}

bool Infantry::isVehicle() const            { return false; }
InfantryType Infantry::getType() const      { return type; }

// Base attack score = type*56 + q*w.
int Infantry::getAttackScore() const        { 
    return int(type)*56 + quantity*weight; 
}

// Reapply quantity rule after merges.
void Infantry::adjustQuantityByRule()       { applyRule(); }

// Stringify infantry details.
std::string Infantry::str() const {
    std::ostringstream oss;
    oss << "Infantry[infantryType=" << infantryTypeToString(type)
        << ",quantity="          << quantity
        << ",weight="            << weight
        << ",position="          << pos.str()
        << "]";
    return oss.str();
}

// Internal “commando/desertion” rule.
void Infantry::applyRule() {
    // 1. Base score + special bonus for SPECIALFORCES & perfect square weight.
    int base = int(type)*56 + quantity*weight;
    if (type == SPECIALFORCES && isPerfectSquare(weight)) {
        base += 75;
    }

    // 2. Sum digits of (base + digits of 1975) repeatedly until <10.
    int t = base;
    int y = 1975;
    while (y) { t += y % 10; y /= 10; }
    while (t >= 10) {
        int sum = 0;
        while (t) { sum += (t % 10); t /= 10; }
        t = sum;
    }

    // 3. Adjust quantity by +20% if t>7, –10% if t<3.
    if (t > 7)       quantity = int(std::ceil(quantity * 1.2));
    else if (t < 3)  quantity = int(std::ceil(quantity * 0.9));
    if (quantity < 0) quantity = 0;
}

// ---- UnitList: singly‐linked in‐memory container --------------

UnitList::UnitList(int c)
  : head(nullptr), tail(nullptr),
    vCnt(0), iCnt(0), cap(c), enforceCap(false) {}

UnitList::~UnitList() { clear(); }

// Enable or disable capacity check.
void UnitList::setEnforceCapacity(bool on) { enforceCap = on; }

// Alias for insert().
void UnitList::appendSeized(Unit* u) {
    if (u) insert(u);
}

// Delete all nodes but _not_ the Units themselves.
void UnitList::clear() {
    Node* p = head;
    while (p) {
        Node* nx = p->next;
        delete p;
        p = nx;
    }
    head = tail = nullptr;
    vCnt = iCnt = 0;
}

// Try merging `u` with existing same‐type unit; returns true if merged.
bool UnitList::merge(Unit* u) {
    for (Node* p = head; p; p = p->next) {
        if (u->isVehicle() == p->u->isVehicle()) {
            if (u->isVehicle()) {
                Vehicle* nv = static_cast<Vehicle*>(u);
                Vehicle* ov = static_cast<Vehicle*>(p->u);
                if (nv->getType() == ov->getType()) {
                    ov->quantity += nv->getQuantity();
                    return true;
                }
            } else {
                Infantry* ni = static_cast<Infantry*>(u);
                Infantry* oi = static_cast<Infantry*>(p->u);
                if (ni->getType() == oi->getType()) {
                    oi->quantity += ni->getQuantity();
                    return true;
                }
            }
        }
    }
    return false;
}

// Insert a unit pointer into the list:
// 1) No duplicates
// 2) Merge same type
// 3) Respect capacity if enforced
// 4) Vehicles go to tail, infantry to head
bool UnitList::insert(Unit* u) {
    if (!u) return false;

    // 1) reject duplicate pointer
    for (Node* p = head; p; p = p->next) {
        if (p->u == u) return false;
    }

    // 2) merge if possible
    if (merge(u)) return true;

    // 3) capacity guard
    if (enforceCap && (vCnt + iCnt) >= cap) return false;

    // 4) create new node
    Node* n = new Node{u, nullptr};

    // 5) empty list?
    if (!head) {
        head = tail = n;
        if (u->isVehicle()) ++vCnt;
        else                 ++iCnt;
        return true;
    }

    // 6) non‐empty: append vehicle to tail, infantry at head
    if (u->isVehicle()) {
        tail->next = n;
        tail = n;
        ++vCnt;
    } else {
        n->next = head;
        head = n;
        ++iCnt;
    }
    return true;
}

// Remove specific Unit pointers in `drop` (does not delete the Units).
void UnitList::remove(const std::vector<Unit*>& drop) {
    for (size_t di = 0; di < drop.size(); ++di) {
        Unit* u = drop[di];
        Node* prev = nullptr;
        Node* cur  = head;
        while (cur) {
            if (cur->u == u) {
                Node* nx = cur->next;
                // relink
                if (prev) prev->next = nx;
                else       head      = nx;
                if (cur == tail) tail = prev;
                // adjust counts
                if (cur->u->isVehicle()) --vCnt;
                else                        --iCnt;
                delete cur;
                break;
            }
            prev = cur;
            cur  = cur->next;
        }
    }
}

// Extract all Unit pointers into a vector and clear the list.
std::vector<Unit*> UnitList::extractAll() {
    std::vector<Unit*> out;
    Node* p = head;
    while (p) {
        out.push_back(p->u);
        p = p->next;
    }
    clear();
    return out;
}

// Count of vehicles
int UnitList::vehicles()  const { return vCnt; }
// Count of infantry
int UnitList::infantries() const { return iCnt; }

// Serialize list contents
std::string UnitList::str() const {
    std::ostringstream oss;
    oss << "UnitList[count_vehicle=" << vCnt
        << ";count_infantry="       << iCnt;
    if (head) {
        oss << ";";
        bool first = true;
        for (Node* p = head; p; p = p->next) {
            if (!first) oss << ",";
            first = false;
            oss << p->u->str();
        }
    }
    oss << "]";
    return oss.str();
}

// Check presence of a vehicle type
bool UnitList::isContain(VehicleType vt) const {
    for (Node* p = head; p; p = p->next) {
        if (p->u->isVehicle() &&
            static_cast<Vehicle*>(p->u)->getType() == vt)
            return true;
    }
    return false;
}

// Check presence of an infantry type
bool UnitList::isContain(InfantryType it) const {
    for (Node* p = head; p; p = p->next) {
        if (!p->u->isVehicle() &&
            static_cast<Infantry*>(p->u)->getType() == it)
            return true;
    }
    return false;
}

// ---- TerrainElement --------------------------
TerrainElement::TerrainElement(const Position& p)
  : pos(p) {}
TerrainElement::~TerrainElement() {}
const Position& TerrainElement::getPos() const { return pos; }

Road::Road(const Position& p)           : TerrainElement(p) {}
void Road::getEffect(Army*)             {}

Mountain::Mountain(const Position& p)   : TerrainElement(p) {}

void Mountain::getEffect(Army* a) {
    if (!a || a->getBattleField() == nullptr) return;

    Position center = getPos();
    bool isLib = a->isLiberation();
    double radius   = isLib ? 2.0 : 4.0;
    double ibonus   = isLib ? 0.30 : 0.20;
    double vpenalty = isLib ? 0.10 : 0.05;
    int lf = a->getLF(), ex = a->getEXP();

    // PUBLICLY iterate every Unit* in the UnitList
    a->units()->forEach([&](Unit* u) {
        double d = u->getPos().dist(center);
        if (d <= radius) {
            int s = u->getAttackScore();
            if (u->isVehicle())   lf -= int(s * vpenalty);
            else                   ex += int(s * ibonus);
        }
    });

    if (lf < 0) lf = 0;
    if (ex < 0) ex = 0;
    a->setLF(lf);
    a->setEXP(ex);
}
// ← Insert the missing Urban constructor here:
Urban::Urban(const Position& p)
  : TerrainElement(p) {}

River::River(const Position& p)          : TerrainElement(p) {}

void River::getEffect(Army* a) {
    if (!a || !a->getBattleField()) return;
    Position center = getPos();
    int ex = a->getEXP();

    // walk every unit via forEach
    a->units()->forEach([&](Unit* u) {
        if (!u->isVehicle()) {
            double d = u->getPos().dist(center);
            if (d <= 2.0) {
                ex -= int(u->getAttackScore() * 0.10);
            }
        }
    });

    a->setEXP(std::max(0, ex));
}

void Urban::getEffect(Army* a) {
    if (!a || !a->getBattleField()) return;
    Position center = getPos();
    bool isLib = a->isLiberation();
    int lf = a->getLF(), ex = a->getEXP();

    a->units()->forEach([&](Unit* u) {
        double d = u->getPos().dist(center);
        int s = u->getAttackScore();

        if (!u->isVehicle()) {
            auto* inf = static_cast<Infantry*>(u);
            auto  t   = inf->getType();
            if (isLib && (t==SPECIALFORCES||t==REGULARINFANTRY) && d<=5.0)
                ex += int((2.0 * s)/d);
            else if (!isLib && t==REGULARINFANTRY && d<=3.0)
                ex += int((3.0 * s)/(2.0 * d));
        }
        else if (isLib && d<=2.0) {
            auto* v = static_cast<Vehicle*>(u);
            if (v->getType()==ARTILLERY)
                lf -= int(s * 0.5);
        }
    });

    a->setLF(std::max(0, lf));
    a->setEXP(std::max(0, ex));
}

Fortification::Fortification(const Position& p)
  : TerrainElement(p) {}

void Fortification::getEffect(Army* a) {
    if (!a || !a->getBattleField()) return;
    Position center = getPos();
    bool isLib = a->isLiberation();
    int lf = a->getLF(), ex = a->getEXP();

    a->units()->forEach([&](Unit* u) {
        double d = u->getPos().dist(center);
        if (d <= 2.0) {
            int s = u->getAttackScore();
            if (isLib) {
                if (u->isVehicle()) lf -= int(s * 0.2);
                else                ex -= int(s * 0.2);
            } else {
                if (u->isVehicle()) lf += int(s * 0.2);
                else                ex += int(s * 0.2);
            }
        }
    });

    a->setLF(std::max(0, lf));
    a->setEXP(std::max(0, ex));
}

SpecialZone::SpecialZone(const Position& p)
  : TerrainElement(p) {}
void SpecialZone::getEffect(Army* a) {
    // add this check
    if (!a || a->getBattleField() == nullptr) return;

    Position center = getPos();
    a->units()->forEach([&](Unit* u){
        if (u->getPos().dist(center) <= 1.0) {
            u->scaleQuantity(2.0);
            u->scaleWeight(0.0);
        }
    });
    a->update();
}


// ---- BattleField ------------------------------
bool BattleField::hasTerrainAt(int x,int y) const {
    for (auto* e : elems)
        if (e->getPos().getRow()==x && e->getPos().getCol()==y)
            return true;
    return false;
}

BattleField::BattleField(
    int r,int c,
    const std::vector<Position*>& f,
    const std::vector<Position*>& rv,
    const std::vector<Position*>& fo,
    const std::vector<Position*>& ub,
    const std::vector<Position*>& sp
) : R(r), C(c) {
    for (auto* p : f)   elems.push_back(new Mountain(*p));
    for (auto* p : rv)  elems.push_back(new River(*p));
    for (auto* p : fo)  elems.push_back(new Fortification(*p));
    for (auto* p : ub)  elems.push_back(new Urban(*p));
    for (auto* p : sp)  elems.push_back(new SpecialZone(*p));
    // fill roads
    for (int x = 0; x < R; ++x) {
        for (int y = 0; y < C; ++y) {
            if (!hasTerrainAt(x,y))
                elems.push_back(new Road(Position(x,y)));
        }
    }
}

BattleField::~BattleField() {
    for (auto* e : elems) delete e;
}

void BattleField::apply(Army* a) {
    for (auto* e : elems) e->getEffect(a);
}

std::string BattleField::str() const {
    std::ostringstream oss;
    oss << "BattleField[n_rows=" << R
        << ",n_cols="   << C
        << "]";
    return oss.str();
}

TerrainElement* BattleField::getElement(int r,int c) const {
    for (auto* e : elems)
        if (e->getPos().getRow()==r && e->getPos().getCol()==c)
            return e;
    return nullptr;
}

// ---- Army --------------------------------------
Army::Army(const std::string& nm)
  : LF(0), EXP(0), name(nm), unitList(nullptr), bf(nullptr)
{}

Army::~Army() { delete unitList; }

int Army::getLF()  const { return LF; }
int Army::getEXP() const { return EXP; }

void Army::setLF(int v)  { LF  = clampInt(v, 0, 1000); }
void Army::setEXP(int v) { EXP = clampInt(v, 0, 500); }

UnitList* Army::units() const { return unitList; }

// In hcmcampaign.cpp

// Remove the old extractAll version entirely and use:

void Army::update() {
    int newLF  = 0;
    int newEXP = 0;
    // Traverse the list without modifying it:
    unitList->forEach([&](Unit* u) {
        if (u->isVehicle())  newLF  += u->getAttackScore();
        else                 newEXP += u->getAttackScore();
    });
    setLF(newLF);
    setEXP(newEXP);
}


// helper for best combination
// Inside LiberationArmy.cpp (or hcmcampaign.cpp), replace your existing bestCombo:

std::pair<int,std::vector<Unit*>>
LiberationArmy::bestCombo(const std::vector<Unit*>& arr, int target) {
    int n = (int)arr.size();
    // Precompute each unit’s score
    std::vector<std::pair<int,int>> scoreIdx;
    scoreIdx.reserve(n);
    for (int i = 0; i < n; ++i)
        scoreIdx.emplace_back(arr[i]->getAttackScore(), i);

    std::vector<Unit*> best;
    const int INF = 1<<30;          // large sentinel value instead of numeric_limits
    int bestSum = INF;
    int total   = 1 << n;

    // Enumerate all non-empty subsets
    for (int mask = 1; mask < total; ++mask) {
        int sum = 0;
        std::vector<Unit*> cur;
        for (int i = 0; i < n; ++i) {
            if (mask & (1<<i)) {
                sum += scoreIdx[i].first;
                cur.push_back(arr[i]);
            }
        }
        // Keep the smallest sum ≥ target
        if (sum >= target && sum < bestSum) {
            bestSum = sum;
            best    = cur;
        }
    }
    return {bestSum, best};
}



// ---- LiberationArmy ----------------------------
LiberationArmy::LiberationArmy(Unit** arr,int sz,BattleField* b)
  : Army("LiberationArmy")
{
    bf   = b;
    unitList = new UnitList(sz);
    for (int i = 0; i < sz; ++i) unitList->insert(arr[i]);
    update();
}

LiberationArmy::LiberationArmy(Unit** arr,
                               int sz,
                               const std::string& nm,
                               BattleField* b)
  : Army(nm)
{
    bf = b;
    unitList = new UnitList(sz);

    // 1) Compute initial LF/EXP from raw units
    int sumLF = 0, sumEXP = 0;
    for (int i = 0; i < sz; ++i) {
        if (arr[i]->isVehicle())
            sumLF  += arr[i]->getAttackScore();
        else
            sumEXP += arr[i]->getAttackScore();
    }
    setLF(sumLF);
    setEXP(sumEXP);

    // 2) Insert (and merge) into unitList
    for (int i = 0; i < sz; ++i) {
        unitList->insert(arr[i]);
    }

    // 3) Re-apply infantry quantity rule on merged infantry nodes
    unitList->forEach([&](Unit* u){
        if (!u->isVehicle()) {
            static_cast<Infantry*>(u)->adjustQuantityByRule();
        }
    });

    // NOTE: we intentionally do NOT call update() here,
    // so LF/EXP stay as the raw sums computed above.
}
bool LiberationArmy::isLiberation() const {
    return true;
}

// ---- LiberationArmy::fight (no auto) ----
void LiberationArmy::fight(Army* enemy, bool defense) {
    if (enemy == nullptr) return;

    int origLF  = LF;
    int origEXP = EXP;
    double mul  = defense ? 1.3 : 1.5;
    setLF(static_cast<int>(LF * mul));
    setEXP(static_cast<int>(EXP * mul));

    if (!defense) {
        // OFFENSE
        std::vector<Unit*> infArr = unitList->subset(
            [](Unit* u){ return !u->isVehicle(); }
        );
        std::vector<Unit*> vehArr = unitList->subset(
            [](Unit* u){ return  u->isVehicle(); }
        );

        // Get infantry combo
        std::pair<int,std::vector<Unit*>> bcI =
            bestCombo(infArr, enemy->getEXP());
        int sINF = bcI.first;
        std::vector<Unit*> comboI = bcI.second;

        // Get vehicle combo
        std::pair<int,std::vector<Unit*>> bcV =
            bestCombo(vehArr, enemy->getLF());
        int sVEH = bcV.first;
        std::vector<Unit*> comboV = bcV.second;

        const int INF = 1<<30;
        bool winI = (sINF < INF);
        bool winV = (sVEH < INF);

        // 1) Complete victory
        if (winI && winV) {
            unitList->remove(comboI);
            unitList->remove(comboV);

            std::vector<Unit*> loot = enemy->units()->extractAll();
            for (size_t i = 0; i < loot.size(); ++i) {
                unitList->insert(loot[i]);
            }

            unitList->setEnforceCapacity(
                unitList->vehicles() + unitList->infantries()
            );
            update();
            enemy->units()->clear();
            enemy->setLF(0);
            enemy->setEXP(0);
            return;
        }

        // 2) Partial victory
        if (winI || winV) {
            bool onlyInf = winI && !winV;
            int myScore    = onlyInf ? EXP : LF;
            int theirScore = onlyInf ? enemy->getEXP() : enemy->getLF();

            if (myScore > theirScore) {
                std::vector<Unit*>& keep = 
                    (onlyInf ? comboI : comboV);
                unitList->remove(keep);

                std::vector<Unit*> drop;
                if (onlyInf) {
                    drop = unitList->subset(
                        [](Unit* u){ return u->isVehicle(); }
                    );
                } else {
                    drop = unitList->subset(
                        [](Unit* u){ return !u->isVehicle(); }
                    );
                }
                unitList->remove(drop);

                std::vector<Unit*> loot = enemy->units()->extractAll();
                for (size_t i = 0; i < loot.size(); ++i) {
                    unitList->insert(loot[i]);
                }

                unitList->setEnforceCapacity(
                    unitList->vehicles() + unitList->infantries()
                );
                update();
                enemy->units()->clear();
                enemy->setLF(0);
                enemy->setEXP(0);
            }
            else {
                // stalemate: restore
                setLF(origLF);
                setEXP(origEXP);
            }
            return;
        }

        // 3) No possible attack → restore
        setLF(origLF);
        setEXP(origEXP);
        return;
    }

    // DEFENSE
    if (LF >= enemy->getLF() && EXP >= enemy->getEXP()) {
        // defend successfully → loot
        std::vector<Unit*> loot = enemy->units()->extractAll();
        for (size_t i = 0; i < loot.size(); ++i) {
            unitList->insert(loot[i]);
        }
        update();
        enemy->units()->clear();
        enemy->setLF(0);
        enemy->setEXP(0);
    }
    else if (LF < enemy->getLF() && EXP < enemy->getEXP()) {
        // both indices lower → reinforce via Fibonacci
        std::vector<Unit*> all = unitList->extractAll();
        for (size_t i = 0; i < all.size(); ++i) {
            Unit* u = all[i];
            int q = u->getQuantity();
            int a = 0, b = 1;
            while (b < q) {
                int c = a + b;
                a = b;
                b = c;
            }
            u->scaleQuantity(static_cast<double>(b) / q);
            unitList->insert(u);
        }
        update();
    }
    else {
        // one index lower → desertion
        std::vector<Unit*> all = unitList->extractAll();
        for (size_t i = 0; i < all.size(); ++i) {
            Unit* u = all[i];
            u->scaleQuantity(0.9);
            unitList->insert(u);
        }
        update();
    }
}

std::string LiberationArmy::str() const {
    std::ostringstream oss;
    oss << "LiberationArmy[LF=" << LF
        << ",EXP=" << EXP
        << ",unitList=" << unitList->str()
        << ",battleField=";
    if (bf != nullptr) {
        oss << bf->str();
    }
    oss << "]";
    return oss.str();
}

// ---- ARVN ----

ARVN::ARVN(Unit** arr, int sz, BattleField* b)
  : Army("ARVN")
{
    bf = b;
    unitList = new UnitList(sz);
    for (int i = 0; i < sz; ++i) {
        unitList->insert(arr[i]);
    }
    update();
}

ARVN::ARVN(Unit** arr, int sz, const std::string& nm, BattleField* b)
  : Army(nm)
{
    bf = b;
    unitList = new UnitList(sz);
    for (int i = 0; i < sz; ++i) {
        unitList->insert(arr[i]);
    }
    update();
}

bool ARVN::isLiberation() const {
    return false;
}

void ARVN::fight(Army* enemy, bool defense) {
    if (enemy == nullptr) return;

    if (!defense) {
        // OFFENSE: always loses
        std::vector<Unit*> all = unitList->extractAll();
        for (size_t i = 0; i < all.size(); ++i) {
            Unit* u = all[i];
            u->scaleQuantity(0.8);
            if (u->getQuantity() > 0) {
                unitList->insert(u);
            }
        }
        update();
    }
    else {
        // DEFENSE
        if (unitList->vehicles() == 0 && unitList->infantries() == 0) {
            setLF(0);
            setEXP(0);
        } else {
            std::vector<Unit*> all = unitList->extractAll();
            for (size_t i = 0; i < all.size(); ++i) {
                Unit* u = all[i];
                u->scaleWeight(0.8);
                unitList->insert(u);
            }
            update();
        }
    }
}

std::string ARVN::str() const {
    std::ostringstream oss;
    oss << "ARVN[LF=" << LF
        << ",EXP=" << EXP
        << ",unitList=" << unitList->str()
        << ",battleField=";
    if (bf != nullptr) {
        oss << bf->str();
    }
    oss << "]";
    return oss.str();
}


// ---- Configuration -----------------------------

static std::vector<Position*> parsePositions(const std::string& s) {
    std::vector<Position*> out;
    // Scan for every '(' ... ')'
    for (size_t i = 0; i + 1 < s.size(); ++i) {
        if (s[i] == '(') {
            // find matching ')'
            size_t j = i + 1;
            while (j < s.size() && s[j] != ')') ++j;
            if (j >= s.size()) break;

            // extract substring "(r,c)"
            std::string token;
            token.reserve(j - i + 1);
            for (size_t k = i; k <= j; ++k) token.push_back(s[k]);

            // now parse row and col from token "[0]='(', then digits..."
            int sign = 1, row = 0, col = 0;
            size_t p = 1;
            if (token[p] == '+' || token[p] == '-') {
                if (token[p] == '-') sign = -1;
                ++p;
            }
            while (p < token.size() && std::isdigit((unsigned char)token[p])) {
                row = row * 10 + (token[p++] - '0');
            }
            row *= sign;

            // skip comma
            while (p < token.size() && token[p] != ',') ++p;
            if (p < token.size() && token[p] == ',') ++p;

            // parse col (reset sign)
            sign = 1;
            if (token[p] == '+' || token[p] == '-') {
                if (token[p] == '-') sign = -1;
                ++p;
            }
            while (p < token.size() && std::isdigit((unsigned char)token[p])) {
                col = col * 10 + (token[p++] - '0');
            }
            col *= sign;

            out.push_back(new Position(row, col));
            i = j;
        }
    }
    return out;
}

static std::vector<Unit*> parseUnits(const std::string& s) {
    std::vector<Unit*> out;
    // find '[' and ']'
    int openB = -1, closeB = -1;
    for (size_t k = 0; k < s.size(); ++k) {
        if (s[k] == '[' && openB < 0) openB = (int)k;
        if (s[k] == ']')               closeB = (int)k;
    }
    if (openB < 0 || closeB <= openB) return out;

    size_t i = openB + 1;
    while (i < (size_t)closeB) {
        // skip commas/spaces
        while (i < (size_t)closeB &&
              (std::isspace((unsigned char)s[i]) || s[i] == ',')) ++i;
        if (i >= (size_t)closeB) break;

        // read NAME
        std::string name;
        while (i < (size_t)closeB && std::isupper((unsigned char)s[i])) {
            name.push_back(s[i++]);
        }

        // expect '('
        if (i >= (size_t)closeB || s[i] != '(') break;
        ++i;

        // parse qty
        int sign = 1, qty = 0;
        if (s[i] == '+' || s[i] == '-') {
            if (s[i] == '-') sign = -1;
            ++i;
        }
        while (i < s.size() && std::isdigit((unsigned char)s[i])) {
            qty = qty * 10 + (s[i++] - '0');
        }
        qty *= sign;
        if (i < s.size() && s[i] == ',') ++i;

        // parse weight
        sign = 1; int w = 0;
        if (s[i] == '+' || s[i] == '-') {
            if (s[i] == '-') sign = -1;
            ++i;
        }
        while (i < s.size() && std::isdigit((unsigned char)s[i])) {
            w = w * 10 + (s[i++] - '0');
        }
        w *= sign;
        if (i < s.size() && s[i] == ',') ++i;

        // parse Position (expect '(' then r,c then ')')
        if (i >= s.size() || s[i] != '(') break;
        ++i;
        // row
        sign = 1; int row = 0;
        if (s[i] == '+' || s[i] == '-') {
            if (s[i] == '-') sign = -1;
            ++i;
        }
        while (i < s.size() && std::isdigit((unsigned char)s[i])) {
            row = row * 10 + (s[i++] - '0');
        }
        row *= sign;
        if (i < s.size() && s[i] == ',') ++i;
        // col
        sign = 1; int col = 0;
        if (s[i] == '+' || s[i] == '-') {
            if (s[i] == '-') sign = -1;
            ++i;
        }
        while (i < s.size() && std::isdigit((unsigned char)s[i])) {
            col = col * 10 + (s[i++] - '0');
        }
        col *= sign;
        if (i < s.size() && s[i] == ')') ++i;
        Position pos(row, col);
        if (i < s.size() && s[i] == ',') ++i;

        // parse owner
        sign = 1; int owner = 0;
        if (s[i] == '+' || s[i] == '-') {
            if (s[i] == '-') sign = -1;
            ++i;
        }
        while (i < s.size() && std::isdigit((unsigned char)s[i])) {
            owner = owner * 10 + (s[i++] - '0');
        }
        owner *= sign;
        // skip to closing ')'
        while (i < s.size() && s[i] != ')') ++i;
        if (i < s.size() && s[i] == ')') ++i;

        // build unit
        static const std::vector<std::string> vehNames = {
            "TRUCK","MORTAR","ANTIAIRCRAFT","ARMOREDCAR","APC","ARTILLERY","TANK"
        };
        int vt_i = findIndex(vehNames, name);
        if (vt_i >= 0) {
            out.push_back(new Vehicle(qty, w, pos, static_cast<VehicleType>(vt_i)));
            continue;
        }
        static const std::vector<std::string> infNames = {
            "SNIPER","ANTIAIRCRAFTSQUAD","MORTARSQUAD",
            "ENGINEER","SPECIALFORCES","REGULARINFANTRY"
        };
        int it_i = findIndex(infNames, name);
        if (it_i >= 0) {
            out.push_back(new Infantry(qty, w, pos, static_cast<InfantryType>(it_i)));
        }
    }
    return out;
}

Configuration::Configuration(const std::string& path)
  : num_rows(0), num_cols(0), eventCode(0)
{
    std::ifstream f(path.c_str());
    if (!f.is_open()) {
        throw std::runtime_error("Cannot open config file: " + path);
    }

    std::string line;
    while (std::getline(f, line)) {
        // strip CR
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // manual trim
        size_t a = 0, b = line.size();
        while (a < b && std::isspace((unsigned char)line[a])) ++a;
        while (b > a && std::isspace((unsigned char)line[b-1])) --b;
        if (a >= b) continue;
        std::string t = line.substr(a, b - a);

        // split on '='
        size_t eq = std::string::npos;
        for (size_t k = 0; k < t.size(); ++k) {
            if (t[k] == '=') { eq = k; break; }
        }
        if (eq == std::string::npos) continue;

        // key and value
        size_t ka = 0, kb = eq;
        while (ka < kb && std::isspace((unsigned char)t[ka])) ++ka;
        while (kb > ka && std::isspace((unsigned char)t[kb-1])) --kb;
        std::string key = t.substr(ka, kb - ka);

        size_t va = eq + 1, vb = t.size();
        while (va < vb && std::isspace((unsigned char)t[va])) ++va;
        while (vb > va && std::isspace((unsigned char)t[vb-1])) --vb;
        std::string val = t.substr(va, vb - va);

        // handle each key
        if (key == "NUM_ROWS") {
            num_rows = std::atoi(val.c_str());
        }
        else if (key == "NUM_COLS") {
            num_cols = std::atoi(val.c_str());
        }
        else if (key == "ARRAY_FOREST") {
            arrayForest = parsePositions(val);
        }
        else if (key == "ARRAY_RIVER") {
            arrayRiver = parsePositions(val);
        }
        else if (key == "ARRAY_FORTIFICATION") {
            arrayFortification = parsePositions(val);
        }
        else if (key == "ARRAY_URBAN") {
            arrayUrban = parsePositions(val);
        }
        else if (key == "ARRAY_SPECIAL_ZONE") {
            arraySpecialZone = parsePositions(val);
        }
        else if (key == "UNIT_LIST") {
            std::vector<Unit*> tmp = parseUnits(val);
            // distribute based on original owner encoded in parseUnits
            for (size_t k = 0; k < tmp.size(); ++k) {
                // even -> liberation, odd -> ARVN
                if ((k % 2) == 0) liberationUnits.push_back(tmp[k]);
                else              ARVNUnits.push_back(tmp[k]);
            }
        }
        else if (key == "EVENT_CODE") {
            int raw = std::atoi(val.c_str());
            eventCode = (raw < 0 ? 0 : raw % 100);
        }
    }
}


// ---- Configuration Destructor & Getters ----

Configuration::~Configuration() {
    for (std::size_t i = 0; i < arrayForest.size(); ++i) {
        delete arrayForest[i];
    }
    for (std::size_t i = 0; i < arrayRiver.size(); ++i) {
        delete arrayRiver[i];
    }
    for (std::size_t i = 0; i < arrayFortification.size(); ++i) {
        delete arrayFortification[i];
    }
    for (std::size_t i = 0; i < arrayUrban.size(); ++i) {
        delete arrayUrban[i];
    }
    for (std::size_t i = 0; i < arraySpecialZone.size(); ++i) {
        delete arraySpecialZone[i];
    }
    for (std::size_t i = 0; i < liberationUnits.size(); ++i) {
        delete liberationUnits[i];
    }
    for (std::size_t i = 0; i < ARVNUnits.size(); ++i) {
        delete ARVNUnits[i];
    }
}

const std::vector<Position*>& Configuration::getForestPositions() const {
    return arrayForest;
}
const std::vector<Position*>& Configuration::getRiverPositions() const {
    return arrayRiver;
}
const std::vector<Position*>& Configuration::getFortificationPositions() const {
    return arrayFortification;
}
const std::vector<Position*>& Configuration::getUrbanPositions() const {
    return arrayUrban;
}
const std::vector<Position*>& Configuration::getSpecialZonePositions() const {
    return arraySpecialZone;
}

std::vector<Unit*> Configuration::stealLiberation() {
    return liberationUnits;
}
std::vector<Unit*> Configuration::stealARVN() {
    return ARVNUnits;
}

int Configuration::getNumRows() const {
    return num_rows;
}
int Configuration::getNumCols() const {
    return num_cols;
}
int Configuration::getEventCode() const {
    return eventCode;
}

// ---- Configuration::str() without lambdas or auto ----

std::string Configuration::str() const {
    std::ostringstream oss;
    oss << "["
        << "num_rows="   << num_rows
        << ",num_cols="  << num_cols;

    // arrayForest
    oss << ",arrayForest=[";
    for (std::size_t i = 0; i < arrayForest.size(); ++i) {
        if (i > 0) oss << ",";
        oss << arrayForest[i]->str();
    }
    oss << "]";

    // arrayRiver
    oss << ",arrayRiver=[";
    for (std::size_t i = 0; i < arrayRiver.size(); ++i) {
        if (i > 0) oss << ",";
        oss << arrayRiver[i]->str();
    }
    oss << "]";

    // arrayFortification
    oss << ",arrayFortification=[";
    for (std::size_t i = 0; i < arrayFortification.size(); ++i) {
        if (i > 0) oss << ",";
        oss << arrayFortification[i]->str();
    }
    oss << "]";

    // arrayUrban
    oss << ",arrayUrban=[";
    for (std::size_t i = 0; i < arrayUrban.size(); ++i) {
        if (i > 0) oss << ",";
        oss << arrayUrban[i]->str();
    }
    oss << "]";

    // arraySpecialZone
    oss << ",arraySpecialZone=[";
    for (std::size_t i = 0; i < arraySpecialZone.size(); ++i) {
        if (i > 0) oss << ",";
        oss << arraySpecialZone[i]->str();
    }
    oss << "]";

    // liberationUnits
    oss << ",liberationUnits=[";
    for (std::size_t i = 0; i < liberationUnits.size(); ++i) {
        if (i > 0) oss << ",";
        oss << liberationUnits[i]->str();
    }
    oss << "]";

    // ARVNUnits
    oss << ",ARVNUnits=[";
    for (std::size_t i = 0; i < ARVNUnits.size(); ++i) {
        if (i > 0) oss << ",";
        oss << ARVNUnits[i]->str();
    }
    oss << "]";

    // eventCode
    oss << ",eventCode=" << eventCode
        << "]";
    return oss.str();
}

// ---- HCMCampaign Constructor & Destructor without auto ----

HCMCampaign::HCMCampaign(const std::string& path) {
    cfg = new Configuration(path);

    // build battlefield
    bf = new BattleField(
        cfg->getNumRows(),
        cfg->getNumCols(),
        cfg->getForestPositions(),
        cfg->getRiverPositions(),
        cfg->getFortificationPositions(),
        cfg->getUrbanPositions(),
        cfg->getSpecialZonePositions()
    );

    // explicitly name the vectors
    std::vector<Unit*> libU = cfg->stealLiberation();
    std::vector<Unit*> arvU = cfg->stealARVN();

    // copy into raw arrays
    Unit** la = new Unit*[ libU.size() ];
    for (std::size_t i = 0; i < libU.size(); ++i) {
        la[i] = libU[i];
    }

    Unit** aa = new Unit*[ arvU.size() ];
    for (std::size_t i = 0; i < arvU.size(); ++i) {
        aa[i] = arvU[i];
    }

    lib  = new LiberationArmy(la, libU.size(), "LiberationArmy", bf);
    arvn = new ARVN          (aa, arvU.size(), "ARVN",            bf);

    delete[] la;
    delete[] aa;
}

HCMCampaign::~HCMCampaign() {
    delete lib;
    delete arvn;
    delete bf;
    delete cfg;
}

void HCMCampaign::run() {
    bf->apply(lib);
    bf->apply(arvn);
    if (cfg->getEventCode() < 75) {
        lib->fight(arvn, false);
    } else {
        arvn->fight(lib,   false);
        lib->fight(arvn, false);
    }
}

std::string HCMCampaign::printResult() const {
    std::ostringstream oss;
    oss << "LIBERATIONARMY[LF=" << lib->getLF()
        << ",EXP="           << lib->getEXP()
        << "]-ARVN[LF="      << arvn->getLF()
        << ",EXP="           << arvn->getEXP()
        << "]";
    return oss.str();
}
