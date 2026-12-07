// A handle owns one floater slot of the water simulation (the data is allocated from, and freed to,
// the water manager). Update returns whether the floater is now initialised.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_pData (named in w31.overrides.csv), ResetInitialised, m_pSimulation.
// WaterManager's functions are called as ordinary static calls here.
#include "WaterFloaterHandle.h"
#include "WaterManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "WaterFloaterData.h"
#include "Water13Simulation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

void WaterFloaterHandle::Create()
{
	m_pData = WaterManager::ms_pSE_RTTI_SINGLETON->AllocFloater();
}

void WaterFloaterHandle::Destroy()
{
	if (m_pData != 0)
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->FreeFloater(m_pData);
		m_pData = 0;
	}
}

void WaterFloaterHandle::ResetInitialised()
{
	if (m_pData != 0)
	{
		m_pData->m_pSimulation = 0;
	}
}

// Update: on first use the floater is initialised from the matrix (its position and up row) and,
// once it is, the matrix is made orthonormal around the up row it was given (up normalised, then
// the forward row as side x up and the side row as up x forward, each normalised); the water
// simulation then floats the matrix's position.
bool WaterFloaterHandle::Update(SlSimdMath::SlMatrix4& matrix, unsigned int flags)
{
	WaterFloaterData* const data = m_pData;
	if (data == 0)
	{
		return 0;
	}
	if (data->m_pSimulation == 0)
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->InitialiseFloater(matrix.row[3], *data, matrix.row[1], flags);
		if (m_pData->m_pSimulation != 0)
		{
			using namespace SlSimdMath;
			Normalise3(SlVec(matrix.row[1])).Store(matrix.row[1]);
			Cross3(SlVec(matrix.row[0]), SlVec(matrix.row[1])).Store(matrix.row[2]);
			Normalise3(SlVec(matrix.row[2])).Store(matrix.row[2]);
			Cross3(SlVec(matrix.row[1]), SlVec(matrix.row[2])).Store(matrix.row[0]);
			Normalise3(SlVec(matrix.row[0])).Store(matrix.row[0]);
		}
	}
	WaterFloaterData* const floater = m_pData;
	::Water13Simulation* const simulation = floater->m_pSimulation;
	if (simulation == 0)
	{
		return 0;
	}
	simulation->UpdateFloater(*floater, matrix.row[3]);
	return 1;
}
