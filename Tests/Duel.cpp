#include "../Source/Shardverse/TideRules.h"
#include <cassert>
using namespace Tide;
int main()
{
    int verdict = 0;
    assert(!Decide(4, 2, 20, verdict) && !Decide(4, 3, 501, verdict) && !Decide(6, 3, 100, verdict));
    assert(Decide(5, 3, 150, verdict) && !Decide(4, 3, 150, verdict) && verdict == 2);
    verdict = 0;
    assert(Decide(4, 3, 0, verdict) && verdict == 1);
    for (int p = 0; p < 4; ++p)
        for (int i = 0; i < 4; ++i)
        {
            Clock c;
            int m = 100, h = 50;
            bool friendTarget = Friendly(p, i);
            assert(!c.Cast(p, i, 0, m, h, 0, friendTarget, false));
            assert(!c.Cast(p, i, 0, m, h, 0, !friendTarget, true));
            assert(!c.Cast(p, i, 0, m, h, Book[p][i].Range + 1, friendTarget, true));
            assert(c.Cast(p, i, 0, m, h, 0, friendTarget, true));
            assert((friendTarget ? h > 50 : h < 50) && m == 100 - Book[p][i].Cost);
            assert(!c.Cast(p, i, .99f, m, h, 0, friendTarget, true));
            if (Book[p][i].Cooldown > 1)
                assert(!c.Cast(p, i, 1, m, h, 0, friendTarget, true));
        }
    Clock a, b;
    int m = 100, h = 100, n = 100;
    assert(a.Cast(Blades, 0, 0, m, h, 50, false, true));
    assert(a.Cast(Blades, 1, 1, m, h, 50, false, true) && a.Charge == 1 && h == 67);
    assert(a.Cast(Blades, 3, 2, m, h, 50, false, true) && h == 33 && !a.Charge);
    assert(b.Cast(Rift, 0, 0, n, h, 50, false, true, false) && b.Charge == 1);
    assert(b.Cast(Rift, 1, 1, n, h, 50, false, true) && !h);
    assert(!a.Cast(Blades, 0, 4, m, h, 0, false, true));
    h = 100;
    assert(b.Cast(Rift, 0, 2, n, h, 50, false, true));
    assert(b.Cast(Rift, 1, 4, n, h, 50, false, true, false) && h == 74);
    Clock g, v;
    assert(g.Cast(Grove, 0, 0, m, h, 10, false, true) && g.Root == 2);
    assert(g.Cast(Grove, 0, 1, m, h, 10, false, true) && g.LinkHeal == 9);
    assert(g.Cast(Grove, 0, 2, m, h, 10, false, true) && !g.Charge && h == 17);
    assert(v.Cast(Veil, 0, 0, n, h, 20, false, true) && v.LinkHeal == 6);
    assert(v.Cast(Veil, 2, 1, n, h, 10, true, true) && h == 34 && !v.Charge);
    h = 99;
    assert(v.Cast(Veil, 3, 3, n, h, 0, true, true) && h == 100);
    assert(!v.Cast(Veil, 2, 4, n, h, 0, true, true));
    n = 0;
    assert(!v.Cast(Veil, 1, 6, n, h, 0, false, true));
}
