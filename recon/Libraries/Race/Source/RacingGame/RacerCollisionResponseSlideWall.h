#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "RacerSlideWallTypes.h"
#include "RacerParamsClasses.h"

class Racer;
class SlBody;
class SlBodyTimeStep;
class SlCollisionPoint;
class SlCollisionResult;
namespace SlSimdMath { class SlVector4; }

// The ways a vehicle against a wall can slide (m_directions, bits). Guessed: the names, after the solver's
// onlyUp / onlyDown / onlyRight / onlyLeft.
enum SlideWallDirection
{
	kSlideWall_Up = 1,
	kSlideWall_Down = 2,
	kSlideWall_Right = 4,
	kSlideWall_Left = 8
};

class RacerCollisionResponseSlideWall
{
public:
    // Nested type written by hand (Libraries/Race/Source/RacingGame/RacerCollisionResponseSlideWall_Input.inl):
    // what the vehicle response hands ChooseBest / Process / PostSolve (the car builds it in OnPostSolve)
    class Input
    {
    public:
    	SlBody* m_pBody;                      // +0x00
    	SlSimdMath::SlVector4 m_up;           // +0x10 the track up vector
    	float m_scrapeTime;                     // +0x20 against the wall parameters' scrape times (the response's +0x4)
    	float m_clearance;                      // +0x24 how far the body may sit in front of a wall behind the chosen one
    	float m_steerAngle;                     // +0x28 the steering angle
    	float m_holdBack;                       // +0x2C how much of the response is held back (the brake)
    	float m_stickSide;                      // +0x30 the sideways stick
    	float m_throttle;                       // +0x34
    	float m_stickUp;                        // +0x38 the up/down stick
    };

    // Nested type written by hand (Libraries/Race/Source/RacingGame/RacerCollisionResponseSlideWall_Output.inl):
    // the velocities the response works on
    class Output
    {
    public:
    	SlSimdMath::SlVector4 m_velocity;         // +0x00
    	SlSimdMath::SlVector4 m_angularVelocity;  // +0x10
    };

    ~RacerCollisionResponseSlideWall();
    void ChooseBest(const Input &input, Output &output, const RacerParamsCollision::WallParams &params);  // 0x008D5FD0
    void Process(const Input &input, Output &output, const SlBodyTimeStep &step, const RacerParamsCollision::WallParams &params);  // 0x008D7050
    void PostSolve(const Input *input, Output *output, const RacerParamsCollision::WallParams *params, const SlBodyTimeStep &step);  // 0x008D8260
    unsigned int GetFlagsForSideways(SlBody* body) const;  // in line in GetDirectionSlide, no copy
    void Reset(unsigned int);  // 0x00439A90
    int GetAllowUpDown() const;  // 0x008D5D30
    void Update(float);  // 0x008D5F60
    // ChooseBest(const RacerCollisionResponseSlideWall::Input&, RacerCollisionResponseSlideWall::Output&, const RacerParamsCollision::WallParams&);  // 0x008D5FD0
    void UpdatePenetration(SlBody*, SlSimdMath::SlVector4*);  // 0x008D66A0
    unsigned int GetDirectionSlide(SlBody*, SlCollisionPoint*, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x008D6730
    void ResetAll();  // 0x008D7010
    // Process(const RacerCollisionResponseSlideWall::Input&, RacerCollisionResponseSlideWall::Output&, const SlBodyTimeStep&, const RacerParamsCollision::WallParams&);  // 0x008D7050
    // PostSolve(const RacerCollisionResponseSlideWall::Input*, RacerCollisionResponseSlideWall::Output*, const RacerParamsCollision::WallParams*, const SlBodyTimeStep&);  // 0x008D8260
    RacerCollisionResponseSlideWall(unsigned int, Racer*);  // 0x008D83E0
    // ~RacerCollisionResponseSlideWall();  // 0x008D8470
    void SolverIterate(SlCollisionResult*, SlBody*);  // 0x008D84A0

    SlCollisionPoint * m_pContacts; // +0x0
    unsigned int m_numContacts; // +0x4
    unsigned int m_capacity; // +0x8
    Racer * m_pRacer; // +0xC
    SlSimdMath::SlVector4 m_triangle[3]; // +0x10
    int m_touching; // +0x40
    float m_holdTime; // +0x44
    float m_elapsed; // +0x48
    unsigned int m_directions; // +0x4C
    SlCollisionPoint * m_pChosen; // +0x50
    int m_allowUpDown; // +0x54
    float m_step; // +0x58
    unsigned int m_flaggedPoint; // +0x5C
    unsigned int m_corner; // +0x60
    unsigned int m_behind; // +0x64
    int m_sliding; // +0x68
    SlSimdMath::SlVector4 m_push; // +0x70
    RacerSlideWallPlane m_planes[10]; // +0x80
    unsigned int m_planeCount; // +0x1C0
};
