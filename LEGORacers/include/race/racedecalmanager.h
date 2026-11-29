#ifndef RACEDECALMANAGER_H
#define RACEDECALMANAGER_H

#include "decomp.h"
#include "golmath.h"
#include "golmodelentity.h"
#include "types.h"
#include "util/decalgeometry.h"

class GolD3DRenderDevice;
class GolExport;
class GdbVertexArray;
class GolCollidableEntity;
class GolModelBase;
struct ColorRGBA;

// VTABLE: LEGORACERS 0x004b478c
// SIZE 0x0c
class RaceDecalManager {
public:
	RaceDecalManager();
	virtual ~RaceDecalManager(); // vtable+0x00

	// SYNTHETIC: LEGORACERS 0x00492600
	// RaceDecalManager::`scalar deleting destructor'

	void Destroy();

	// VTABLE: LEGORACERS 0x004b4788
	// SIZE 0x334
	class Trail {
	public:
		enum {
			c_active = 1 << 0,
			c_fading = 1 << 1,
			c_slotsWrapped = 1 << 2,
			c_liveSegment = 1 << 3,
			c_firstSample = 1 << 4,
			c_samplePending = 1 << 5,
		};

		// SYNTHETIC: LEGORACERS 0x00492760
		// RaceDecalManager::Trail::`vector deleting destructor'

		Trail();
		virtual ~Trail(); // vtable+0x00

		// SIZE 0x98
		struct ModelEntry {
			void SetPosition(const GolVec3& p_position) { m_entity.SetPosition(p_position); }
			void VTable0x50(GolModelBase* p_model, LegoFloat p_modelDistance)
			{
				m_entity.SetPrimaryModel(p_model, p_modelDistance);
			}
			void ResetModelState() { m_entity.ResetModelState(); }
			void EnableFlagBit1() { m_entity.EnableFlagBit1(); }

			GolModelEntity m_entity; // 0x00
			LegoU32 m_vertexCount;   // 0x90
			LegoU32 m_triangleCount; // 0x94
		};

		// SIZE 0x9c
		struct ModelSlot {
			GolModelBase* m_model; // 0x00
			ModelEntry m_entry;    // 0x04
		};

		void Destroy();
		void SetMaterialTable(MaterialTable* p_materialTable);
		LegoU8 SetColor(const ColorRGBA* p_color);
		void Start(LegoU32 p_durationMs);
		void StartFade(LegoU32 p_durationMs);
		void Stop();
		void Update(LegoU32 p_elapsedMs);
		void AddSample(LegoU32 p_elapsedMs, GolVec3 p_position);
		void DrawOpaque(GolD3DRenderDevice* p_renderer);
		void DrawTransparent(GolD3DRenderDevice* p_renderer);
		void BakeSegment();
		void WeldVertices();
		LegoU32 GetDurationMs() const { return m_durationMs; }
		LegoU8 GetFlags() const { return m_flags; }
		LegoBool32 IsActive() const { return m_flags & c_active; }
		void SetWidth(LegoFloat p_width) { m_width = p_width; }

	private:
		friend class RaceDecalManager;

		void Initialize(GolD3DRenderDevice* p_renderer, GolExport* p_golExport, GolCollidableEntity* p_params);

		DecalGeometry m_decal;               // 0x004
		ModelSlot m_slots[3];                // 0x120
		GolExport* m_golExport;              // 0x2f4
		GolCollidableEntity* m_collidable;   // 0x2f8
		GolVec3 m_anchor;                    // 0x2fc
		LegoFloat m_lastX;                   // 0x308
		LegoFloat m_lastY;                   // 0x30c
		LegoFloat m_lastZ;                   // 0x310
		LegoU32 m_durationMs;                // 0x314
		LegoU32 m_segmentMs;                 // 0x318
		LegoU32 m_elapsedMs;                 // 0x31c
		LegoU32 m_slotIndex;                 // 0x320
		LegoFloat m_width;                   // 0x324
		LegoU8 m_flags;                      // 0x328
		undefined m_unk0x329[0x32c - 0x329]; // 0x329
		LegoU32 m_alpha;                     // 0x32c
		LegoFloat m_alphaScale;              // 0x330

		void Reset();
	};

	LegoU32 DrawOpaque(GolD3DRenderDevice* p_renderer);
	LegoU32 DrawTransparent(GolD3DRenderDevice* p_renderer);
	void Initialize(
		GolD3DRenderDevice* p_renderer,
		GolExport* p_golExport,
		GolCollidableEntity* p_params,
		LegoU32 p_count
	);
	Trail* AcquireTrail(LegoU32 p_durationMs);
	void ReleaseTrail(Trail* p_item, LegoU32 p_fadeMs);
	void StopAll();
	void Update(LegoU32 p_elapsedMs);

private:
	Trail* m_items;  // 0x04
	LegoU32 m_count; // 0x08
};

#endif // RACEDECALMANAGER_H
