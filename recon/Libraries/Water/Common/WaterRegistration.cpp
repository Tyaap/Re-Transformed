// The water resources' handlers: put in by
// WaterManager::OnPostManagersInitialised and taken out again by WaterManager::OnDeleteObjects.
#include "WaterRegistration.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "Water13Renderable.h"
#include "Water13Simulation.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"

void WaterRegistration::Create()
{
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<18>::Calc("Water13Renderable", kFnvOffsetBasis) >> 4, &Water13Renderable::Register);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<18>::Calc("Water13Renderable", kFnvOffsetBasis) >> 4, &Water13Renderable::UnRegister);
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<18>::Calc("Water13Simulation", kFnvOffsetBasis) >> 4, &::Water13Simulation::Register);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<18>::Calc("Water13Simulation", kFnvOffsetBasis) >> 4, &::Water13Simulation::UnRegister);
}

void WaterRegistration::Destroy()
{
	SlResourceDatabase::RemoveRegisterHandler(SlStringIdHash<18>::Calc("Water13Renderable", kFnvOffsetBasis) >> 4, &Water13Renderable::Register);
	SlResourceDatabase::RemoveUnRegisterHandler(SlStringIdHash<18>::Calc("Water13Renderable", kFnvOffsetBasis) >> 4, &Water13Renderable::UnRegister);
	SlResourceDatabase::RemoveRegisterHandler(SlStringIdHash<18>::Calc("Water13Simulation", kFnvOffsetBasis) >> 4, &::Water13Simulation::Register);
	SlResourceDatabase::RemoveUnRegisterHandler(SlStringIdHash<18>::Calc("Water13Simulation", kFnvOffsetBasis) >> 4, &::Water13Simulation::UnRegister);
}
