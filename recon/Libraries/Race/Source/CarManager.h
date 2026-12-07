#pragma once
#include "ResourceName.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"

class Racer;
class RacerInfo;
class World;

class CarManager
{
public:
    Racer *AddCar(RacerInfo *, const ResourceName *);
    Racer *AddPlayerCar(RacerInfo *, const ResourceName *);
    void RemoveCar(Racer *);
    CarManager(World *world);
    // CarManager(World*);  // 0x0075D060
    // RemoveCar(Racer*);  // 0x0075D120
    ~CarManager();  // 0x0075D410
    void PreUpdate(float);  // 0x0075D430
    void Update(float);  // 0x0075D460 [file-fp]
    void PostUpdate(float);  // 0x0075D490
    void SynchronisedUpdate();  // 0x0075D4C0
    void OnPreIntegrate(float);  // 0x0075D4E0
    void OnPostIntegrate(float);  // 0x0075D510
    void StopGame();  // 0x0075D540
    // AddPlayerCar(RacerInfo*, const ResourceName*);  // 0x0075D610
    // AddCar(RacerInfo*, const ResourceName*);  // 0x0075DA20

    Racer * m_pCars[100]; // +0x0
    World * m_pWorld; // +0x190
};

class SeFile;

class CarCreation
{
public:
    ~CarCreation();  // 0x0075D560

    SePtr<SeFile > m_carFile; // +0x0
    SePtr<SeFile > m_boatFile; // +0x8
    SePtr<SeFile > m_planeFile; // +0x10
    SePtr<SeFile > m_transformFile; // +0x18
    SlStringT<char> m_characterName; // +0x20
    SlStringT<char> m_name2; // +0x40
    unsigned int m_flags; // +0x60
};
