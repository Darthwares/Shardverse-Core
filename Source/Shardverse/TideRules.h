#pragma once
namespace Tide
{
enum Path
{
    Blades,
    Grove,
    Veil,
    Rift
};
inline constexpr const char *Titles[] = {"WarriorMage", "ElementalDruid", "Mistweaver", "VoidSlinger"};
struct Spell
{
    const char *Name;
    int Cost, Power, Range;
    float Cooldown;
};
inline constexpr Spell Book[4][4] = {
    {{"Sunedge", 0, 14, 300, 1}, {"Rimecut", 0, 14, 300, 1}, {"Reforge", 14, 18, 0, 6}, {"Crossfire", 18, 21, 1250, 3}},
    {{"Seed", 0, 13, 1800, 1}, {"Squall", 15, 22, 1800, 3}, {"Rain", 20, 26, 1800, 5}, {"Briar", 12, 8, 1800, 6}},
    {{"Needle", 0, 11, 1600, 1},
     {"Unravel", 16, 17, 1600, 3},
     {"Stitch", 12, 18, 2000, 2},
     {"Shroud", 15, 22, 2000, 5}},
    {{"Pin", 0, 12, 2400, 1}, {"Collapse", 18, 14, 2400, 3}, {"Borrow", 12, 20, 0, 6}, {"Horizon", 14, 9, 2100, 6}}};
inline bool Friendly(int path, int slot)
{
    return slot == 2 || (path == Veil && slot == 3);
}
inline bool Decide(int slot, int shards, float distance, int &verdict)
{
    if (verdict || shards < 3 || distance >= 500 || (slot != 4 && slot != 5))
        return false;
    verdict = slot - 3;
    return true;
}
// The chosen shore determines who still remembers the drowned family.
inline bool ReadName(int verdict,int stage,float distance)
{
    return (verdict==1 || verdict==2) && (stage==0 || stage==1) && distance>=0 && distance<=320;
}
inline bool ValidHistory(int shards,int verdict,int stage,int signals=0,int mending=0)
{
    return shards>=0 && shards<=3 && verdict>=0 && verdict<=2 && stage>=0 && stage<=2 &&
        (!verdict || shards==3) && (!stage || verdict) &&
        signals>=0 && signals<=3 && (!signals || stage==2) &&
        mending>=0 && mending<=2 && (!mending || signals>0);
}
inline bool Mend(int signals,int step,float distance)
{
    return signals>=1 && signals<=3 && step>=0 && step<2 && distance>=0 && distance<=255;
}
inline bool LightSignal(int verdict,int stage,int signals,float distance)
{
    return (verdict==1 || verdict==2) && stage==2 && signals>=0 && signals<3 &&
        distance>=0.f && distance<=320.f;
}
struct Clock
{
    float Ready[4]{}, Global = 0;
    int Last = -1, Charge = 0;
    float Root = 0;
    int LinkHeal = 0;
    bool Cast(int path, int slot, float now, int &mana, int &hp, float distance, bool ally, bool clear,
              bool same = true)
    {
        if (path < 0 || path >= 4 || slot < 0 || slot >= 4 || hp <= 0 || ally != Friendly(path, slot) || !clear)
            return false;
        const auto &s = Book[path][slot];
        if (now < Global || now < Ready[slot] || mana < s.Cost || distance > s.Range || (ally && hp >= 100))
            return false;
        int power = s.Power;
        Root = 0;
        LinkHeal = 0;
        switch (path)
        {
        case Blades:
            if (slot < 2)
            {
                if (Last >= 0 && Last != slot)
                {
                    if (Charge < 3)
                        ++Charge;
                    power += 5;
                }
                Last = slot;
            }
            else
            {
                power += Charge * (slot == 2 ? 9 : 13);
                Charge = 0;
            }
            break;
        case Grove:
            // The current season modifies the spell, then turns.
            if (Charge == 0 && !ally)
                Root = 2;
            if (Charge == 1)
            {
                if (ally)
                    power += 18;
                else
                    LinkHeal = 9;
            }
            if (Charge == 2 && !ally)
                power += 18;
            if (slot == 3)
                Root = 4;
            Charge = (Charge + 1) % 3;
            break;
        case Veil:
            if (slot < 2)
            {
                if (Charge < 4)
                    ++Charge;
                LinkHeal = slot == 1 ? 16 : 6;
            }
            else if (slot == 2)
            {
                power += Charge * 10;
                Charge = 0;
            }
            else if (Charge < 4)
                ++Charge;
            break;
        case Rift:
            if (!ally && !same)
                Charge = 0;
            if (slot == 0 && Charge < 3)
                ++Charge;
            if (slot == 1)
            {
                power += 17 * Charge;
                Charge = 0;
            }
            if (slot == 3)
                Root = 1 + Charge;
            break;
        }
        hp += ally ? power : -power;
        hp = hp < 0 ? 0 : (hp > 100 ? 100 : hp);
        mana -= s.Cost;
        Global = now + 1;
        Ready[slot] = now + s.Cooldown;
        return true;
    }
};
} // namespace Tide
