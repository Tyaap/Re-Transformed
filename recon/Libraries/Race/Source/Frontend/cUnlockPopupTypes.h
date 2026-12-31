#pragma once
// cUnlockPopupHelper::m_pUpgradeFinished: polled while a trophy's 3D upgrade plays (cGrandPrixSelect_UpdateUnlockAnimations,
// cWorldTourChapterSelect_UpdateUnlockAnimations or one that is always finished); true once the upgrade is over.
typedef bool (*cUnlockUpgradeFinishedFn)();
