#ifndef ALGOREGISTRY_H
#define ALGOREGISTRY_H

#include <QString>
#include "openept_algo.h"
#include "core/SimulatorTypes.h"

/*******************************************************************************
 * AlgoRegistry - every algorithm the simulator can run.
 *
 * The list is the prebuilt Algo library (OPENEPT_ALGO_Count / _Get) followed by
 * the user algorithms of UserAlgos/user_algos.c. The simulator knows nothing
 * else about them: each one is a name plus create / reset / step / destroy
 * (openept_algo_desc_t), and is referred to by its index here (algoId_t).
 ******************************************************************************/
namespace AlgoRegistry
{
    int                        count();
    const openept_algo_desc_t *get(algoId_t id);          // nullptr if out of range
    QString                    name(algoId_t id);          // "" if out of range
    bool                       isUserAlgo(algoId_t id);
    algoId_t                   indexOf(const QString &name);   // -1 if not found
}

#endif // ALGOREGISTRY_H
