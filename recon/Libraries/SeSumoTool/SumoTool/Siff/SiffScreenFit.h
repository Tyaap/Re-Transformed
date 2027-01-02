#pragma once
// Not in the original: the 2D screens (menus, HUD) on a display of any shape. They are made for 16:9 and keep that
// shape, as large as fits, in the middle of the screen: on a wider screen with room at the sides, on a narrower one
// above and below. The scenes, the HUD and the menus go on working in their own 0..1 units (the 16:9 area); the
// renderer takes a position to the screen's 0..1 units as it makes the vertices, and what comes from the screen (the
// mouse, a touch, a place in the 3D view) is taken the other way. At 16:9 the two are the same.
// (The original fitted the screens to the width and held them to the top.)

class CObjectEntry;

float SeWindowManager_GetDefaultAspect();  // 0x0053F320

namespace SiffScreenFit
{
	const float kDesignAspect = 16.0f / 9.0f;
	// shapes this near to 16:9 count as it (1366 x 768)
	const float kAspectSlack = 0.002f;

	// one axis of the fit: the 16:9 area's share of the screen, and the size of what is drawn in: 1 for the whole screen, for
	// a split screen view its part of it (0.5, or 1 along the axis that is not split)
	// Two views side by side (SideBySide) are twice as tall as the scene made for a quarter of the screen that they show: there
	// m_size is the scene's own size, m_view the view's, and m_shift moves the area from the corner to its place in the view.
	struct Axis
	{
		float m_share;
		float m_size;
		float m_view;
		float m_shift;

		bool None() const
		{
			return m_share == 1.0f && m_view == m_size;
		}
	};

	// where in a view taller than the area a part of the HUD belongs (CObjectEntry::m_anchor): on a screen narrower than 16:9,
	// and with two views side by side
	enum Anchor
	{
		kAnchor_Middle = 0,
		kAnchor_Top = 1,
		kAnchor_Bottom = 2
	};

	struct Fit
	{
		Axis m_x;
		Axis m_y;

		bool None() const
		{
			return m_x.None() && m_y.None();
		}
	};

	inline Fit ForAspect(float aspect)
	{
		Fit fit = { { 1.0f, 1.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f } };
		if (aspect > kDesignAspect * (1.0f + kAspectSlack))
		{
			fit.m_x.m_share = kDesignAspect / aspect;
		}
		else if (aspect > 0.0f && aspect < kDesignAspect * (1.0f - kAspectSlack))
		{
			fit.m_y.m_share = aspect / kDesignAspect;
		}
		return fit;
	}

	// of the whole screen
	inline Fit Current()
	{
		return ForAspect(SeWindowManager_GetDefaultAspect());
	}

	// whether the race has two views side by side (CameraManager::CreateViewports); they show the HUD scenes of four players
	inline bool& SideBySide()
	{
		static bool s_sideBySide = false;
		return s_sideBySide;
	}

	// a quarter view's height, of the four players' layout
	const float kQuarterHeight = 0.496f;

	// moves the area to the top or the bottom of a view that is taller
	inline void Place(Axis* axis, Anchor anchor)
	{
		if (axis->None())
		{
			return;
		}
		const float middle = axis->m_size * 0.5f;
		const float reach = middle * axis->m_share;  // from the area's middle to its ends
		const float place = anchor == kAnchor_Top ? reach : (anchor == kAnchor_Bottom ? axis->m_view - reach : axis->m_view * 0.5f);
		axis->m_shift = place - middle;
	}

	// of a view of this size (in the screen's 0..1 units): a view's HUD hangs from the view's corner in the screen's scale,
	// and its area is in the middle of the view
	inline Fit ForView(float width, float height)
	{
		Fit fit = Current();
		fit.m_x.m_size = fit.m_x.m_view = width;
		fit.m_y.m_size = fit.m_y.m_view = height;
		if (SideBySide() && width < height * 0.75f)
		{
			// as wide as the view, or as tall on a screen so wide that it would not fit
			const float screen = SeWindowManager_GetDefaultAspect();
			const float wide = screen / kDesignAspect;
			const float most = height / kQuarterHeight;
			fit.m_y.m_size = kQuarterHeight;
			fit.m_y.m_share = wide < most ? wide : most;
			fit.m_x.m_share = wide < most ? 1.0f : most / wide;
			Place(&fit.m_y, kAnchor_Middle);
		}
		return fit;
	}

	// of the window being drawn, for what this object and the groups around it are placed by (ST_EmRenderer.cpp)
	Fit ForDrawnWindow(const CObjectEntry* object);

	// the 16:9 area's units to the screen's, and back (exact at a share of 1), off the corner of what is drawn in
	inline float ToScreen(float value, const Axis& axis)
	{
		const float middle = axis.m_size * 0.5f;
		return (axis.m_share == 1.0f ? value : (value - middle) * axis.m_share + middle) + axis.m_shift;
	}

	inline float FromScreen(float value, const Axis& axis)
	{
		const float middle = axis.m_size * 0.5f;
		const float place = value - axis.m_shift;
		return axis.m_share == 1.0f ? place : (place - middle) / axis.m_share + middle;
	}

	// a point of the screen in the 16:9 area's units (outside 0..1 beside the area)
	inline void PointFromScreen(float* x, float* y)
	{
		const Fit fit = Current();
		*x = FromScreen(*x, fit.m_x);
		*y = FromScreen(*y, fit.m_y);
	}

	// how much of the screen lies to each side of the 16:9 area, in the area's units: its first and last position
	inline float First(const Axis& axis)
	{
		return FromScreen(0.0f, axis);
	}

	inline float Last(const Axis& axis)
	{
		return FromScreen(axis.m_view, axis);
	}

	// Things wait and slide in just off the 16:9 area, which was off the screen: what is drawn beside the area is faded
	// out, but for what follows the 3D view (SumoTool_ShowBesideArea). Two parts, along each axis the screen is longer
	// (positions as parts of the area, 0..1): a position's own share, whole for the little that things at rest reach over
	// the edge, none further out,
	// (narrow, so that the pieces of a panel sliding in, each with its own share below, end at about the same place)
	const float kBesideWhole = 0.015f;
	const float kBesideNone = 0.035f;

	inline float BesideFade(float value)
	{
		const float beside = value < 0.0f ? -value : value - 1.0f;
		return beside <= kBesideWhole ? 1.0f : (beside >= kBesideNone ? 0.0f : (kBesideNone - beside) / (kBesideNone - kBesideWhole));
	}

	// and the share of a thing that reaches from low to high: none wholly beside the area, whole once this much is in it
	inline float InsideShare(float low, float high)
	{
		const float kEnough = 0.015f;
		const float inside = (high < 1.0f ? high : 1.0f) - (low > 0.0f ? low : 0.0f);
		if (inside <= 0.0f)
		{
			return 0.0f;
		}
		const float size = high - low;
		const float enough = size < kEnough ? size : kEnough;
		return inside >= enough ? 1.0f : inside / enough;
	}
}

// the object (by its hash) and what is in it are drawn beside the 16:9 area as in it: what is placed by the 3D view (name
// tags, arrows, reticles) and the mouse cursor
void SumoTool_ShowBesideArea(unsigned int hash);
