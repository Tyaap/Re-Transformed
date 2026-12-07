#pragma once
// Hand-written. cUnlockPopupHelper::m_pUpgradeFinished (+0x1EB0): polled while a trophy's 3D
// upgrade plays (cGrandPrixSelect_UpdateTrophyIdle, cWorldTourChapterSelect_UpdateTrophyUnlock or
// one that is always finished); true once the upgrade is over.
typedef bool (*cUnlockUpgradeFinishedFn)();
