#pragma once
// Hand-written. Where a 2D sound plays: SeAudio_WwiseManager keeps one Wwise game object per route
// ("<name>_OutRoute<i>", m_2DObjects[13]) and gives it the controller mask of its route (kOutRouteMasks 1,
// 0x3F, 0x3E, 2, 4, 8, 0x10, 0x20, 3, 5, 9, 0x11, 0x21 in CreateAudioObjects: bit 0 the main output, bits
// 1-5 the speakers of controllers 1-5).
// Known: the values and masks. Assumed: the enumerator names (the PC game only ever plays on the main
// output).
enum OutputRouting
{
	OutputRouting_Main = 0,
	OutputRouting_All = 1,
	OutputRouting_AllControllers = 2,
	OutputRouting_Controller1 = 3,
	OutputRouting_Controller2 = 4,
	OutputRouting_Controller3 = 5,
	OutputRouting_Controller4 = 6,
	OutputRouting_Controller5 = 7,
	OutputRouting_MainAndController1 = 8,
	OutputRouting_MainAndController2 = 9,
	OutputRouting_MainAndController3 = 10,
	OutputRouting_MainAndController4 = 11,
	OutputRouting_MainAndController5 = 12,
	OutputRouting_Count = 13,
};
