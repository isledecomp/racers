#ifndef RACERBOXBODY_H
#define RACERBOXBODY_H

#include "compat.h"
#include "race/racer/racerrigidbody.h"

class Racer;

// Box-shaped rigid body: inertia tensor from box dimensions.
// VTABLE: LEGORACERS 0x004b0b84
// SIZE 0xe4
class RacerBoxBody : public RacerRigidBody {
public:
	RacerBoxBody();
	void ComputeInertiaTensor() override; // vtable+0x00
	void Initialize(
		GolOrientedEntity* p_body,
		LegoFloat p_mass,
		LegoFloat p_sizeX,
		LegoFloat p_sizeY,
		LegoFloat p_sizeZ
	);
	void SetRacer(Racer* p_racer) { m_racer = p_racer; }
	LegoFloat GetSpeedRampScale() const { return m_speedRampScale; }

	LegoBool32 CalculateBoxContact(
		RacerBoxBody* p_other,
		LegoFloat* p_penetration,
		GolVec3* p_normal,
		GolVec3* p_contactPoint
	);

	LegoFloat m_sizeX;          // 0x0d0
	LegoFloat m_sizeY;          // 0x0d4
	LegoFloat m_sizeZ;          // 0x0d8
	LegoFloat m_speedRampScale; // 0x0dc
	Racer* m_racer;             // 0x0e0

private:
	LegoBool32 TestBoxOverlap(
		RacerBoxBody* p_other,
		LegoFloat* p_penetration,
		GolVec3* p_normal,
		LegoFloat* p_distance0,
		LegoFloat* p_distance1
	);
};

#endif // RACERBOXBODY_H
