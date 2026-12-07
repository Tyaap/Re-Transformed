#pragma once
// Hand-written. The tyre model's two helpers:
// its friction model, chosen by the tyre setup (CarTyreModel::OnCreate: brush 0x3C bytes;
// arcade 0x14; semi-empirical 0x14; the base's),
// and its tyre curve (CarTyreCurveSimple, 0x2C bytes; the base's).
// The friction models' virtual functions: the deleting destructor, Calculate, OnCreate, UpdateSetup (the brush,
// the others empty). The curve's: the deleting destructor, OnCreate,
// Update. The bases' Calculate / UpdateSetup and OnCreate / Update are pure.
// Known: the members CarTyreModel::Calculate, CarWheel and the curve's UpdateSetup use.
// Guessed: nothing beyond the original's names; the member names are assumed. Not verified against
// the running game.

#include "SlMemory/Common/SlMemory.h"

class CarTyreSetup;
class CarTyreCurveBase;

// The tyre model's input (CarTyreModel +0x04), filled by CarWheel::CalcTyreCurveAndForces.
class CarTyreModelInputParams
{
public:
	float m_slipRatio;                          // +0x00
	float m_slipAngle;                          // +0x04 radians
	float m_camber;                             // +0x08 radians
	float m_load;                               // +0x0C
	float m_forwardSpeed;                       // +0x10 the contact's speed along the tyre
	float m_wheelSpeed;                         // +0x14 the tread's speed (radius x spin)
	CarTyreCurveBase* m_pCurve;               // +0x18 the model's curve, set by Calculate
};

class CarTyreFrictionBase
{
public:
	CarTyreFrictionBase()
	{
		m_forwardForce = 0.0f;
		m_sideForce = 0.0f;
		m_aligningTorque = 0.0f;
	}

	virtual ~CarTyreFrictionBase();                                         // 0x004DABE0
	virtual void Calculate(const CarTyreModelInputParams& params) = 0;
	virtual void OnCreate(CarTyreSetup& setup)
	{
		m_pSetup = &setup;
	}
	virtual void UpdateSetup() = 0;

	CarTyreSetup* m_pSetup;                   // +0x04
	float m_forwardForce;                       // +0x08
	float m_sideForce;                          // +0x0C
	float m_aligningTorque;                     // +0x10
};

// The brush model: the forces from the slip normalised by the curve's peaks, combined.
class CarTyreFrictionBrush : public CarTyreFrictionBase
{
public:
	virtual ~CarTyreFrictionBrush();
	virtual void Calculate(const CarTyreModelInputParams& params);       // 0x004DA1C0
	virtual void UpdateSetup();                                             // 0x004DA0F0

	float CalculateNormalisedSlip(float slipRatio, float slipAngle);       // 0x004DA100

	float m_peakSlipRatio;                      // +0x14 the curve's, at most 0.99
	float m_peakSlipAngle;                      // +0x18 the curve's
	float m_tanPeakSlipAngle;                   // +0x1C
	CarTyreModelInputParams m_params;         // +0x20 the last input
};

// The arcade model: the curve's forces as they are.
class CarTyreFrictionArcade : public CarTyreFrictionBase
{
public:
	virtual ~CarTyreFrictionArcade();
	virtual void Calculate(const CarTyreModelInputParams& params);       // 0x004DAC20
	virtual void UpdateSetup();
};

// The semi-empirical model: the curve's forces scaled down where the normalised slips combine
// past one.
class CarTyreFrictionSemiEmperical : public CarTyreFrictionBase
{
public:
	virtual ~CarTyreFrictionSemiEmperical();
	virtual void Calculate(const CarTyreModelInputParams& params);       // 0x004DAC70
	virtual void UpdateSetup();
};

class CarTyreCurveBase
{
public:
	CarTyreCurveBase()
	{
		m_peakSlipRatio = 0.0f;
		m_peakSlipAngle = 0.0f;
		m_inversePeakSlipRatio = 0.0f;
		m_inversePeakSlipAngle = 0.0f;
	}

	virtual ~CarTyreCurveBase();
	virtual void OnCreate(CarTyreSetup& setup) = 0;
	virtual void Update(float slipRatio, float slipAngle, float camber, float load) = 0;

	void UpdateSetup();                     // 0x004D9FF0 (the curve in ESI)

	float m_forwardForce;                       // +0x04 at the slip ratio
	float m_sideForce;                          // +0x08 at the slip angle
	float m_aligningTorque;                     // +0x0C (0 from the simple curve)
	float m_peakForwardForce;                   // +0x10 at the peak slip ratio
	float m_peakSideForce;                      // +0x14 at the peak slip angle
	float m_peakSlipRatio;                      // +0x18 (UpdateSetup: the best of 40 samples)
	float m_peakSlipAngle;                      // +0x1C
	float m_inversePeakSlipRatio;               // +0x20
	float m_inversePeakSlipAngle;               // +0x24
};

// The simple curve: the tyre setup's slip ratio and slip angle curves times the load.
class CarTyreCurveSimple : public CarTyreCurveBase
{
public:
	virtual ~CarTyreCurveSimple();                                          // 0x004DAF00
	virtual void OnCreate(CarTyreSetup& setup);
	virtual void Update(float slipRatio, float slipAngle, float camber, float load);   // 0x004DAF40

	CarTyreSetup* m_pSetup;                   // +0x28
};
