#pragma once
// cUnlockPopupHelper::m_pUpgradeFinished: polled while a trophy's 3D upgrade plays (cGrandPrixSelect_UpdateTrophyIdle,
// cWorldTourChapterSelect_UpdateTrophyUnlock or one that is always finished); true once the upgrade is over.
typedef bool (*cUnlockUpgradeFinishedFn)();
