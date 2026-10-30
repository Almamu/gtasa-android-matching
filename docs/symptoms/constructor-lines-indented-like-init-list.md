# Constructor lines indented like an initializer list

Family: 4.3

**Symptom:** a constructor's member stores are the right ones but scheduled differently: a timer member's
constructor stores land before a bool declared ahead of it, or a member-object constructor's stores come first. The
line table gives the assignments their own lines at column 3 (two tabs), one deeper than body statements (column 2),
and the body proper (`Clear();`, a `Set(...)` call) starts after them.

**Try:** write those lines as the mem-initializer list (`CAttractorScanner() : m_bActivated(true),
m_pPreviousEffect(NULL), m_pPreviousEntity(NULL) { Clear(); }`), and the same in the inline constructors it pulls in
(`CMentalState() : m_iAngerAtPlayer(0), m_bInCarLastTime(false) { m_angerTimer.Set(...); }`). Member
initialisation then runs in declaration order around the member constructors, which is what the original's IR had.
This matched `CAttractorScanner`, `CEventScanner` and `CPedIntelligence`'s constructors in one go (#159); body
assignments in any order didn't.
