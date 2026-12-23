#include "core/algo/AlgoRegistry.h"
#include "core/algo/UserAlgos/user_algos.h"

namespace
{
int libraryCount() { return static_cast<int>(OPENEPT_ALGO_Count()); }
}

int AlgoRegistry::count()
{
    return libraryCount() + static_cast<int>(USER_ALGO_COUNT);
}

const openept_algo_desc_t *AlgoRegistry::get(algoId_t id)
{
    if (id < 0) return nullptr;
    if (id < libraryCount()) return OPENEPT_ALGO_Get(static_cast<uint32_t>(id));
    const int u = id - libraryCount();
    return u < static_cast<int>(USER_ALGO_COUNT) ? USER_ALGOS[u] : nullptr;
}

QString AlgoRegistry::name(algoId_t id)
{
    const openept_algo_desc_t *d = get(id);
    return (d && d->name) ? QString::fromUtf8(d->name) : QString();
}

bool AlgoRegistry::isUserAlgo(algoId_t id)
{
    return id >= libraryCount() && id < count();
}

algoId_t AlgoRegistry::indexOf(const QString &n)
{
    for (int i = 0; i < count(); i++)
        if (name(i) == n) return i;
    return -1;
}
