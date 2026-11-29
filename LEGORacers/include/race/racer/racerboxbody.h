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

	union {
		LegoFloat m_sizeX;
		LegoFloat m_boxSizeX;
	}; // 0x0d0
	union {
		LegoFloat m_sizeY;
		LegoFloat m_boxSizeY;
	}; // 0x0d4
	union {
		LegoFloat m_sizeZ;
		LegoFloat m_boxSizeZ;
	}; // 0x0d8
	union {
		LegoFloat m_speedRampScale;
		LegoFloat m_boxScale;
	}; // 0x0dc
	union {
		Racer* m_racer;
		Racer* m_ownerData;
		void* m_owner;
	}; // 0x0e0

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
